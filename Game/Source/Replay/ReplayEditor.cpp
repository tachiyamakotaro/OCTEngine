/**
 * @file ReplayEditor.cpp
 * @brief リプレイを見る・操作する ImGui
 */
#include "stdafx.h"
#include "ReplayEditor.h"

#include "imgui.h"
#include "Source/Replay/ReplaySystem.h"
#include <cstdio>


namespace
{
	/** 注意の文字の色 */
	const ImVec4 WARNING_COLOR(1.0f, 0.6f, 0.3f, 1.0f);
	/** 再生中の印の色 */
	const ImVec4 REPLAY_COLOR(0.4f, 0.9f, 1.0f, 1.0f);
	/** 選べる再生の速さ */
	constexpr int SPEEDS[] = { 1, 2, 4, 8 };
	/** 画面の上の「REPLAY」の表示の、上からの位置（ピクセル） */
	constexpr float OVERLAY_TOP = 80.0f;
	/** 「REPLAY」の表示の背景の余白（ピクセル） */
	constexpr float OVERLAY_PADDING = 6.0f;

	/** 秒 → "1:23.45" */
	std::string FormatTime(const float seconds)
	{
		const float clamped = seconds > 0.0f ? seconds : 0.0f;
		const int minutes = static_cast<int>(clamped / 60.0f);
		const float rest = clamped - static_cast<float>(minutes) * 60.0f;
		char text[32] = {};
		std::snprintf(text, sizeof(text), "%d:%05.2f", minutes, rest);
		return text;
	}

	/** 出来事のボタンの文字（例："death  0:25.34"） */
	std::string MakeEventLabel(const app::replay::ReplayEvent& event, const int index)
	{
		return std::string(app::replay::ToEventName(event.type)) + "  " + FormatTime(event.time) + "##event" + std::to_string(index);
	}

	/** デバッグの操作をしたときの注意 */
	void DrawDebugEditedWarning(const app::replay::ReplayData& data)
	{
		if (data.IsDebugEdited())
		{
			ImGui::TextColored(WARNING_COLOR, "Debug operations were used (Restart / Warp / Drag...).");
			ImGui::TextColored(WARNING_COLOR, "The replay may not match what happened.");
		}
	}
}


namespace app
{
	namespace replay
	{
		void ReplayEditor::Draw()
		{
			if (!ReplaySystem::IsCreated())
			{
				return;
			}
			ReplaySystem& replay = ReplaySystem::Get();
			if (replay.IsPlaying())
			{
				DrawPlayback(replay);
			}
			else
			{
				DrawRecording(replay);
			}
			DrawFiles(replay);
		}


		void ReplayEditor::DrawOverlay() const
		{
			if (!ReplaySystem::IsCreated() || !ReplaySystem::Get().IsPlaying())
			{
				return;
			}
			const ReplaySystem& replay = ReplaySystem::Get();
			char text[96] = {};
			const char* state = replay.IsFinished() ? "END" : (replay.IsJumping() ? ">>>" : (replay.IsPaused() ? "PAUSE" : ""));
			std::snprintf(text, sizeof(text), "REPLAY  x%d  %s / %s  %s",
				replay.GetSpeed(),
				FormatTime(replay.GetPlayedTime()).c_str(),
				FormatTime(replay.GetPlayback().GetTotalTime()).c_str(),
				state);

			// 画面の上の真ん中に、黒い背景を敷いて出す
			ImDrawList* drawList = ImGui::GetForegroundDrawList();
			const ImVec2 textSize = ImGui::CalcTextSize(text);
			const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
			const ImVec2 position((displaySize.x - textSize.x) * 0.5f, OVERLAY_TOP);
			drawList->AddRectFilled(
				ImVec2(position.x - OVERLAY_PADDING, position.y - OVERLAY_PADDING),
				ImVec2(position.x + textSize.x + OVERLAY_PADDING, position.y + textSize.y + OVERLAY_PADDING),
				IM_COL32(0, 0, 0, 180));
			drawList->AddText(position, ImGui::GetColorU32(REPLAY_COLOR), text);
		}


		void ReplayEditor::DrawRecording(ReplaySystem& replay)
		{
			const ReplayData& recording = replay.GetRecording();
			ImGui::Text("Recording: %s  %s  (%d frames)",
				recording.GetStageName().c_str(),
				FormatTime(recording.GetTotalTime()).c_str(),
				recording.GetFrameCount());
			DrawDebugEditedWarning(recording);

			// 今のステージ（ここまで）
			ImGui::BeginDisabled(recording.IsEmpty());
			if (ImGui::Button("Play This Stage"))
			{
				replay.PlayCurrentRecording();
			}
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("Replay from the stage start to now. (The current play is saved to a file and ends.)");

			// 前のステージ（クリアして次へ進んだときなど）
			const ReplayData& last = replay.GetLastRecording();
			if (!last.IsEmpty())
			{
				ImGui::SameLine();
				const std::string label = "Play Previous (" + last.GetStageName() + ")";
				if (ImGui::Button(label.c_str()))
				{
					replay.PlayLastRecording();
				}
			}
		}


		void ReplayEditor::DrawPlayback(ReplaySystem& replay)
		{
			const ReplayData& playback = replay.GetPlayback();
			ImGui::TextColored(REPLAY_COLOR, "REPLAY: %s", playback.GetStageName().c_str());
			ImGui::Text("%s / %s   (frame %d / %d)",
				FormatTime(replay.GetPlayedTime()).c_str(),
				FormatTime(playback.GetTotalTime()).c_str(),
				replay.GetPlayedFrame(),
				playback.GetFrameCount());
			const float rate = playback.GetFrameCount() > 0
				? static_cast<float>(replay.GetPlayedFrame()) / static_cast<float>(playback.GetFrameCount())
				: 0.0f;
			ImGui::ProgressBar(rate, ImVec2(-1.0f, 0.0f), replay.IsFinished() ? "Finished" : "");
			DrawDebugEditedWarning(playback);

			// 一時停止・1フレーム進める
			if (ImGui::Button(replay.IsPaused() ? "Resume" : "Pause"))
			{
				replay.SetPaused(!replay.IsPaused());
			}
			ImGui::SameLine();
			if (ImGui::Button("Step 1 Frame"))
			{
				replay.StepOneFrame();
			}

			// 速さ
			ImGui::TextUnformatted("Speed");
			for (const int speed : SPEEDS)
			{
				ImGui::SameLine();
				const std::string label = "x" + std::to_string(speed);
				if (ImGui::RadioButton(label.c_str(), replay.GetSpeed() == speed))
				{
					replay.SetSpeed(speed);
				}
			}

			// 出来事へ飛ぶ（その2秒前から見せる）
			const std::vector<ReplayEvent>& events = playback.GetEvents();
			if (!events.empty())
			{
				ImGui::TextUnformatted("Jump to (2 sec before):");
				for (int i = 0; i < static_cast<int>(events.size()); ++i)
				{
					if (ImGui::Button(MakeEventLabel(events[static_cast<std::size_t>(i)], i).c_str()))
					{
						replay.JumpToEvent(events[static_cast<std::size_t>(i)]);
					}
				}
			}

			// 最初から・やめる
			if (ImGui::Button("Replay From Start"))
			{
				replay.PlayCurrentRecording();
			}
			ImGui::SameLine();
			if (ImGui::Button("Back To Play"))
			{
				replay.StopPlayback();
			}
			ImGui::SetItemTooltip("Stop the replay and play this stage from the start.");
		}


		void ReplayEditor::DrawFiles(ReplaySystem& replay)
		{
			if (!ImGui::TreeNode("Replay Files"))
			{
				return;
			}
			if (!m_isFileListLoaded || ImGui::Button("Refresh"))
			{
				m_files = replay.GetFile().ListFiles();
				m_selectedFile = 0;
				m_isFileListLoaded = true;
			}

			if (m_files.empty())
			{
				ImGui::TextUnformatted("No files in Replay/");
			}
			else
			{
				if (m_selectedFile >= static_cast<int>(m_files.size()))
				{
					m_selectedFile = 0;
				}
				if (ImGui::BeginCombo("File", m_files[static_cast<std::size_t>(m_selectedFile)].c_str()))
				{
					for (int i = 0; i < static_cast<int>(m_files.size()); ++i)
					{
						if (ImGui::Selectable(m_files[static_cast<std::size_t>(i)].c_str(), i == m_selectedFile))
						{
							m_selectedFile = i;
						}
					}
					ImGui::EndCombo();
				}
				if (ImGui::Button("Play File"))
				{
					const bool isLoaded = replay.PlayFile(m_files[static_cast<std::size_t>(m_selectedFile)]);
					m_message = isLoaded ? "" : "Could not read the file.";
				}
			}
			if (!m_message.empty())
			{
				ImGui::TextColored(WARNING_COLOR, "%s", m_message.c_str());
			}
			ImGui::TreePop();
		}
	}
}
