/**
 * @file ReplayData.cpp
 * @brief リプレイ1本ぶんの記録
 */
#include "stdafx.h"
#include "ReplayData.h"
#include "nlohmann/json.hpp"
#include <cstdio>
#include <string>


namespace app
{
	namespace replay
	{
		namespace
		{
			/** 項目の並びを書いた順のまま読み書きする（ステージ・セーブの JSON と同じ） */
			using Json = nlohmann::ordered_json;

			/** "format" の値（違えばリプレイのファイルではない） */
			const char* const FILE_FORMAT = "RaySeekerReplay";
			/** ファイルの形の版（形を変えたら上げる。1 はテキストの形だった） */
			constexpr int FILE_VERSION = 2;
			/** 出来事の種類の一覧 */
			constexpr ReplayEventType EVENT_TYPES[] = { ReplayEventType::Death, ReplayEventType::TimeUp, ReplayEventType::Clear };
			/** 1フレームの配列の、何番目に何が入っているか（ファイルの "frameFormat" にも書く） */
			constexpr std::size_t DELTA_TIME_INDEX = 0;
			constexpr std::size_t MOVE_X_INDEX = 1;
			constexpr std::size_t BUTTONS_INDEX = 2;
			constexpr std::size_t TRANSITION_INDEX = 3;
			constexpr std::size_t FRAME_VALUE_COUNT = 4;

			/**
			 * @brief float を、読み戻すと同じ値になる文字列にする
			 * @details 9けたあれば float は元の値に戻る（%.9g）。ずれるとリプレイの動きもずれるため。
			 *          nlohmann の dump は float を double として書くので桁が長くなる。フレームは数が多いので、自分で書いて短くする
			 */
			std::string ToExactText(const float value)
			{
				char text[32] = {};
				std::snprintf(text, sizeof(text), "%.9g", value);
				return text;
			}

			/** 名前 → 出来事の種類（知らない名前なら空） */
			std::optional<ReplayEventType> ToEventType(const std::string& name)
			{
				for (const ReplayEventType type : EVENT_TYPES)
				{
					if (name == ToEventName(type))
					{
						return type;
					}
				}
				return std::nullopt;
			}

			/** 1フレーム → 1行の配列（例：[0.0166667, 0.98, 16, 0]） */
			std::string ToFrameText(const ReplayFrame& frame)
			{
				return "[" + ToExactText(frame.deltaTime)
					+ ", " + ToExactText(frame.input.GetMoveX())
					+ ", " + std::to_string(frame.input.GetPressedBits())
					+ ", " + (frame.isTransitioning ? "1" : "0") + "]";
			}

			/** 1行の配列 → 1フレーム（形が違えば空） */
			std::optional<ReplayFrame> ParseFrame(const Json& node)
			{
				if (!node.is_array() || node.size() < FRAME_VALUE_COUNT)
				{
					return std::nullopt;
				}
				for (std::size_t i = 0; i < FRAME_VALUE_COUNT; ++i)
				{
					if (!node[i].is_number())
					{
						return std::nullopt;
					}
				}
				ReplayFrame frame;
				frame.deltaTime = node[DELTA_TIME_INDEX].get<float>();
				frame.isTransitioning = node[TRANSITION_INDEX].get<int>() != 0;
				const auto bits = static_cast<input::InputSnapshot::PressedBits>(node[BUTTONS_INDEX].get<unsigned int>());
				frame.input = input::InputSnapshot(node[MOVE_X_INDEX].get<float>(), bits);
				return frame;
			}

			/** 日時 → "2026/12/15 19:46:00" */
			std::string ToDateText(const std::tm& time)
			{
				char text[32] = {};
				std::strftime(text, sizeof(text), "%Y/%m/%d %H:%M:%S", &time);
				return text;
			}

			/** "2026/12/15 19:46:00" → 日時（読めなければ 0 のまま） */
			std::tm ParseDateText(const std::string& text)
			{
				std::tm time = {};
				int year = 0;
				int month = 0;
				if (std::sscanf(text.c_str(), "%d/%d/%d %d:%d:%d", &year, &month, &time.tm_mday, &time.tm_hour, &time.tm_min, &time.tm_sec) == 6)
				{
					time.tm_year = year - 1900;
					time.tm_mon = month - 1;
				}
				return time;
			}
		}


		const char* ToEventName(const ReplayEventType type)
		{
			switch (type)
			{
			case ReplayEventType::Death:	return "death";
			case ReplayEventType::TimeUp:	return "timeup";
			case ReplayEventType::Clear:	return "clear";
			default:						return "unknown";
			}
		}


		ReplayData::ReplayData()
			: m_stageIndex(0)
			, m_stageName()
			, m_recordedTime()
			, m_frames()
			, m_events()
			, m_totalTime(0.0f)
			, m_isDebugEdited(false)
		{}


		ReplayData::ReplayData(const int stageIndex, const std::string& stageName, const std::tm& recordedTime)
			: ReplayData()
		{
			m_stageIndex = stageIndex;
			m_stageName = stageName;
			m_recordedTime = recordedTime;
		}


		void ReplayData::AddFrame(const ReplayFrame& frame)
		{
			if (GetFrameCount() >= MAX_FRAME_COUNT)
			{
				return;
			}
			m_frames.push_back(frame);
			m_totalTime += frame.deltaTime;
		}


		void ReplayData::AddEvent(const ReplayEventType type)
		{
			if (m_frames.empty())
			{
				return;
			}
			ReplayEvent event;
			event.type = type;
			event.frame = GetFrameCount() - 1;
			event.time = m_totalTime;
			m_events.push_back(event);
		}


		ReplayFrame ReplayData::GetFrame(const int frame) const
		{
			if (frame < 0 || frame >= GetFrameCount())
			{
				return ReplayFrame();
			}
			return m_frames[static_cast<std::size_t>(frame)];
		}


		int ReplayData::FindFrameAtTime(const float time) const
		{
			float elapsed = 0.0f;
			for (int i = 0; i < GetFrameCount(); ++i)
			{
				if (elapsed >= time)
				{
					return i;
				}
				elapsed += m_frames[static_cast<std::size_t>(i)].deltaTime;
			}
			return GetFrameCount();
		}


		bool ReplayData::IsCleared() const
		{
			for (const ReplayEvent& event : m_events)
			{
				if (event.type == ReplayEventType::Clear)
				{
					return true;
				}
			}
			return false;
		}


		ReplaySummary ReplayData::Summarize() const
		{
			ReplaySummary summary;
			summary.stageName = m_stageName;
			summary.recordedTime = m_recordedTime;
			summary.totalTime = m_totalTime;
			summary.isDebugEdited = m_isDebugEdited;
			for (const ReplayEvent& event : m_events)
			{
				summary.deathCount += event.type == ReplayEventType::Death ? 1 : 0;
				summary.timeUpCount += event.type == ReplayEventType::TimeUp ? 1 : 0;
				summary.isCleared = summary.isCleared || event.type == ReplayEventType::Clear;
			}
			return summary;
		}


		void ReplayData::WriteTo(std::ostream& out) const
		{
			// 見出しは名前付き、フレームは1行に1つの配列（名前を毎フレーム書くと、5倍くらいの大きさになるため）
			out << "{\n";
			out << "\t\"format\": " << Json(FILE_FORMAT).dump() << ",\n";
			out << "\t\"version\": " << FILE_VERSION << ",\n";
			out << "\t\"stage\": { \"index\": " << m_stageIndex << ", \"name\": " << Json(m_stageName).dump() << " },\n";
			out << "\t\"date\": " << Json(ToDateText(m_recordedTime)).dump() << ",\n";
			out << "\t\"debugEdited\": " << (m_isDebugEdited ? "true" : "false") << ",\n";

			// 出来事（1行に1つ）
			out << "\t\"events\": [";
			for (std::size_t i = 0; i < m_events.size(); ++i)
			{
				const ReplayEvent& event = m_events[i];
				out << (i == 0 ? "\n" : ",\n")
					<< "\t\t{ \"type\": \"" << ToEventName(event.type) << "\""
					<< ", \"frame\": " << event.frame
					<< ", \"time\": " << ToExactText(event.time) << " }";
			}
			out << (m_events.empty() ? "],\n" : "\n\t],\n");

			// 時間制限を手で変えたフレーム（1行に1つ。ほとんどの記録では空）
			out << "\t\"timerChanges\": [";
			bool isFirstTimerChange = true;
			for (std::size_t i = 0; i < m_frames.size(); ++i)
			{
				const std::optional<timer::TimerManualState>& change = m_frames[i].timerChange;
				if (!change)
				{
					continue;
				}
				out << (isFirstTimerChange ? "\n" : ",\n")
					<< "\t\t{ \"frame\": " << i
					<< ", \"remaining\": " << ToExactText(change->remaining)
					<< ", \"paused\": " << (change->isPaused ? "true" : "false") << " }";
				isFirstTimerChange = false;
			}
			out << (isFirstTimerChange ? "],\n" : "\n\t],\n");

			// フレーム（1行に1つ。並びは frameFormat の順）
			out << "\t\"frameFormat\": [\"deltaTime\", \"moveX\", \"buttons\", \"isTransitioning\"],\n";
			out << "\t\"frames\": [";
			for (std::size_t i = 0; i < m_frames.size(); ++i)
			{
				out << (i == 0 ? "\n\t\t" : ",\n\t\t") << ToFrameText(m_frames[i]);
			}
			out << (m_frames.empty() ? "]\n" : "\n\t]\n");
			out << "}\n";
		}


		std::optional<ReplayData> ReplayData::ReadFrom(std::istream& in)
		{
			// 形が違うファイルでも止まらないように、例外を出さずに読む（ステージの JSON と同じくコメントも許す）
			const Json root = Json::parse(in, nullptr, false, true);
			if (root.is_discarded() || !root.is_object())
			{
				return std::nullopt;
			}
			// リプレイのファイルか・版が合うか
			if (root.value("format", std::string()) != FILE_FORMAT || root.value("version", 0) != FILE_VERSION)
			{
				return std::nullopt;
			}
			if (!root.contains("frames") || !root["frames"].is_array())
			{
				return std::nullopt;
			}

			ReplayData data;
			if (root.contains("stage") && root["stage"].is_object())
			{
				const Json& stage = root["stage"];
				data.m_stageIndex = stage.value("index", 0);
				data.m_stageName = stage.value("name", std::string());
			}
			data.m_recordedTime = ParseDateText(root.value("date", std::string()));
			data.m_isDebugEdited = root.value("debugEdited", false);

			if (root.contains("events") && root["events"].is_array())
			{
				for (const Json& node : root["events"])
				{
					const std::optional<ReplayEventType> type = node.is_object()
						? ToEventType(node.value("type", std::string()))
						: std::nullopt;
					if (!type)
					{
						continue;
					}
					ReplayEvent event;
					event.type = *type;
					event.frame = node.value("frame", 0);
					event.time = node.value("time", 0.0f);
					data.m_events.push_back(event);
				}
			}

			const Json& frames = root["frames"];
			data.m_frames.reserve(frames.size());
			for (const Json& node : frames)
			{
				if (const std::optional<ReplayFrame> frame = ParseFrame(node))
				{
					data.AddFrame(*frame);
				}
			}

			// 時間制限を手で変えたフレーム（ない記録もある）
			if (root.contains("timerChanges") && root["timerChanges"].is_array())
			{
				for (const Json& node : root["timerChanges"])
				{
					const int frame = node.is_object() ? node.value("frame", -1) : -1;
					if (frame < 0 || frame >= data.GetFrameCount())
					{
						continue;
					}
					timer::TimerManualState state;
					state.remaining = node.value("remaining", 0.0f);
					state.isPaused = node.value("paused", false);
					data.m_frames[static_cast<std::size_t>(frame)].timerChange = state;
				}
			}
			return data;
		}
	}
}
