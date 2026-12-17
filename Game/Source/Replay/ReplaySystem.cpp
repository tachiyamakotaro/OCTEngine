/**
 * @file ReplaySystem.cpp
 * @brief リプレイの記録と再生
 */
#include "stdafx.h"
#include "ReplaySystem.h"
#include "Source/Stage/StageCatalog.h"
#include <algorithm>
#include <ctime>


namespace app
{
	namespace replay
	{
		ReplaySystem* ReplaySystem::m_instance = nullptr;


		namespace
		{
			/**
			 * @brief ステージを終えたときに、記録をファイルに書き出すか
			 * @details 提出用の ROM などでファイルを作りたくないときは false にする（記録と再生はできる）
			 */
			constexpr bool IS_SAVE_ENABLED = true;
			/** 出来事へ飛ぶとき、その何秒前から見せるか */
			constexpr float JUMP_LEAD_TIME = 2.0f;
			/** 早送りで飛ぶ間、1フレームにゲームを何回進めるか（大きいほど速いが、そのフレームが重くなる） */
			constexpr int JUMP_STEPS_PER_FRAME = 16;
			/** 再生の速さのいちばん速い値 */
			constexpr int MAX_SPEED = 8;

			/** 今の日時（この PC の時刻） */
			std::tm GetLocalNow()
			{
				const std::time_t now = std::time(nullptr);
				std::tm localTime = {};
				localtime_s(&localTime, &now);
				return localTime;
			}

			/**
			 * @brief 記録のステージの番号（名前で探す。表の並びを変えても、同じステージを読むように）
			 * @details 名前が見つからなければ、記録した番号を使う
			 */
			int FindStageIndex(const ReplayData& data)
			{
				for (int i = 0; i < stage::STAGE_COUNT; ++i)
				{
					if (data.GetStageName() == stage::STAGE_INFO_TABLE[i].name)
					{
						return i;
					}
				}
				return data.GetStageIndex();
			}
		}


		ReplaySystem::ReplaySystem()
			: m_mode(ReplayMode::Idle)
			, m_recording()
			, m_recordingPath()
			, m_lastRecording()
			, m_playback()
			, m_reservedPlayback()
			, m_reservedJumpFrame(-1)
			, m_isRestartRequested(false)
			, m_cursor(0)
			, m_playedTime(0.0f)
			, m_jumpFrame(-1)
			, m_speed(1)
			, m_isPaused(false)
			, m_isStepRequested(false)
			, m_file()
		{}


		void ReplaySystem::BeginStage(const int stageIndex, const std::string& stageName)
		{
			m_isRestartRequested = false;

			// 再生が予約されていれば、その記録を最初から再生する
			if (m_reservedPlayback)
			{
				m_mode = ReplayMode::Playing;
				m_playback = std::move(*m_reservedPlayback);
				m_reservedPlayback.reset();
				m_cursor = 0;
				m_playedTime = 0.0f;
				m_jumpFrame = m_reservedJumpFrame;
				m_reservedJumpFrame = -1;
				m_isPaused = false;
				m_isStepRequested = false;
				return;
			}

			// なければ、ふつうに遊ぶ：ここから記録する
			m_mode = ReplayMode::Recording;
			m_recording = ReplayData(stageIndex, stageName, GetLocalNow());
			m_recordingPath.clear();
		}


		void ReplaySystem::EndStage()
		{
			if (m_mode == ReplayMode::Recording && !m_recording.IsEmpty())
			{
				// 出来事があった記録だけ、最後まで書き直す（クリアのあとの演出や、最後に死んでから遊んだ所まで入れる）
				if (m_recording.HasEvents())
				{
					SaveRecording();
				}
				m_lastRecording = std::move(m_recording);
			}
			m_recordingPath.clear();
			// 再生していた記録は「もう一度見る」ために残しておく（m_playback）
			m_recording = ReplayData();
			m_mode = ReplayMode::Idle;
		}


		int ReplaySystem::GetStepCount() const
		{
			if (m_mode != ReplayMode::Playing)
			{
				// 記録中（とインゲームの外）は、いつも1回
				return 1;
			}
			// シーンを作り直すまでの間・最後まで再生したあとは止める
			const int remaining = m_playback.GetFrameCount() - m_cursor;
			if (m_isRestartRequested || remaining <= 0)
			{
				return 0;
			}
			// 早送りで飛んでいる途中
			if (IsJumping())
			{
				return (std::min)(JUMP_STEPS_PER_FRAME, m_jumpFrame - m_cursor);
			}
			if (m_isStepRequested)
			{
				return 1;
			}
			if (m_isPaused)
			{
				return 0;
			}
			return (std::min)(m_speed, remaining);
		}


		ReplayFrame ReplaySystem::NextFrame(const ReplayFrame& liveFrame)
		{
			if (m_mode == ReplayMode::Recording)
			{
				m_recording.AddFrame(liveFrame);
				return liveFrame;
			}
			if (m_mode != ReplayMode::Playing)
			{
				return liveFrame;
			}

			const ReplayFrame frame = m_playback.GetFrame(m_cursor);
			++m_cursor;
			m_playedTime += frame.deltaTime;
			m_isStepRequested = false;
			if (m_cursor >= m_jumpFrame)
			{
				m_jumpFrame = -1;
			}
			return frame;
		}


		void ReplaySystem::RecordEvent(const ReplayEventType type)
		{
			if (m_mode == ReplayMode::Recording)
			{
				m_recording.AddEvent(type);
				// 死んだ・クリアした所までを、すぐファイルで見られるようにする
				SaveRecording();
			}
		}


		void ReplaySystem::MarkDebugEdited()
		{
			if (m_mode == ReplayMode::Recording)
			{
				m_recording.MarkDebugEdited();
			}
		}


		void ReplaySystem::PlayCurrentRecording()
		{
			if (m_mode == ReplayMode::Playing)
			{
				ReservePlayback(m_playback, -1);
				return;
			}
			if (m_mode == ReplayMode::Recording && !m_recording.IsEmpty())
			{
				ReservePlayback(m_recording, -1);
			}
		}


		void ReplaySystem::PlayLastRecording()
		{
			if (!m_lastRecording.IsEmpty())
			{
				ReservePlayback(m_lastRecording, -1);
			}
		}


		bool ReplaySystem::PlayFile(const std::filesystem::path& path)
		{
			const std::optional<ReplayData> data = m_file.Load(path);
			if (!data || data->IsEmpty())
			{
				return false;
			}
			ReservePlayback(*data, -1);
			return true;
		}


		void ReplaySystem::StopPlayback()
		{
			if (m_mode != ReplayMode::Playing)
			{
				return;
			}
			// 何も予約せずに作り直す → BeginStage でふつうに遊ぶ（記録する）ほうになる
			m_reservedPlayback.reset();
			m_isRestartRequested = true;
		}


		void ReplaySystem::SetSpeed(const int speed)
		{
			m_speed = (std::max)(1, (std::min)(speed, MAX_SPEED));
		}


		void ReplaySystem::StepOneFrame()
		{
			m_isPaused = true;
			m_isStepRequested = true;
		}


		void ReplaySystem::JumpToEvent(const ReplayEvent& event)
		{
			JumpToFrame(m_playback.FindFrameAtTime(event.time - JUMP_LEAD_TIME));
		}


		void ReplaySystem::JumpToFrame(const int frame)
		{
			if (m_mode != ReplayMode::Playing)
			{
				return;
			}
			const int target = (std::max)(0, (std::min)(frame, m_playback.GetFrameCount()));
			// 先へ飛ぶ：今の続きから早送りする
			if (target >= m_cursor)
			{
				m_jumpFrame = target;
				return;
			}
			// 前に戻る：途中の状態には戻せないので、シーンを作り直して最初から早送りする
			ReservePlayback(m_playback, target);
		}


		void ReplaySystem::SaveRecording()
		{
			if (!IS_SAVE_ENABLED)
			{
				return;
			}
			if (m_recordingPath.empty())
			{
				const std::optional<std::filesystem::path> path = m_file.SaveAsNewFile(m_recording);
				m_recordingPath = path.value_or(std::filesystem::path());
				return;
			}
			m_file.Overwrite(m_recordingPath, m_recording);
		}


		void ReplaySystem::ReservePlayback(const ReplayData& data, const int jumpFrame)
		{
			m_reservedPlayback = data;
			m_reservedJumpFrame = jumpFrame;
			// 記録したステージで作り直す（DebugScene::Start は今のステージの JSON を読む）
			stage::SetCurrentStageIndex(FindStageIndex(data));
			m_isRestartRequested = true;
		}
	}
}
