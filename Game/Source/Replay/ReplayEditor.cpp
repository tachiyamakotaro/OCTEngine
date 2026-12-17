/**
 * @file ReplayEditor.cpp
 * @brief リプレイを見る・操作する ImGui
 */
#include "stdafx.h"
#include "ReplayEditor.h"

#include "imgui.h"
#include "Source/Core/FileDialog.h"
#include "Source/Replay/ReplaySystem.h"
#include <algorithm>
#include <cstdio>
#include <ctime>


namespace
{
	/** 注意の文字の色 */
	const ImVec4 WARNING_COLOR(1.0f, 0.6f, 0.3f, 1.0f);
	/** 再生中の印の色 */
	const ImVec4 REPLAY_COLOR(0.4f, 0.9f, 1.0f, 1.0f);
	/** 一覧を開いている間、フォルダを見直す間隔（秒）。ほかのビルドで遊んだリプレイが、閉じなくても出てくるように */
	constexpr double AUTO_REFRESH_INTERVAL = 2.0;
	/** ファイルの一覧の表の高さ（行の数） */
	constexpr float FILE_TABLE_ROWS = 10.0f;
	/** 選べる再生の速さ */
	constexpr int SPEEDS[] = { 1, 2, 4, 8 };
	/**
	 * @brief 「REPLAY」の表示の位置（画面の左上からの割合。1920x1080 のときの左 40・上 130 ピクセル）
	 * @details 画面の左上の「● リプレイ中」（ReplayIndicatorUI）のすぐ下に出す（真ん中の上は時間制限の表示とかぶるため）
	 */
	constexpr float OVERLAY_LEFT_RATE = 40.0f / 1920.0f;
	constexpr float OVERLAY_TOP_RATE = 130.0f / 1080.0f;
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

	/** 出来事の数 */
	int CountEvents(const app::replay::ReplayData& data, const app::replay::ReplayEventType type)
	{
		int count = 0;
		for (const app::replay::ReplayEvent& event : data.GetEvents())
		{
			count += event.type == type ? 1 : 0;
		}
		return count;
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

			// 画面の左上（「● リプレイ中」の下）に、黒い背景を敷いて出す
			ImDrawList* drawList = ImGui::GetForegroundDrawList();
			const ImVec2 textSize = ImGui::CalcTextSize(text);
			const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
			const ImVec2 position(displaySize.x * OVERLAY_LEFT_RATE, displaySize.y * OVERLAY_TOP_RATE);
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
			ImGui::Text("Deaths: %d  Time ups: %d  %s",
				CountEvents(recording, ReplayEventType::Death),
				CountEvents(recording, ReplayEventType::TimeUp),
				recording.IsCleared() ? "Cleared" : "");
			DrawDebugEditedWarning(recording);

			// 今のステージ（ここまで）
			ImGui::BeginDisabled(recording.IsEmpty());
			if (ImGui::Button("Play This Stage"))
			{
				replay.PlayCurrentRecording();
			}
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("Replay this stage from the start to now. The current play ends here.\n(It is saved to a file only if you died, timed out or cleared.)");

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
			const ReplayFile& file = replay.GetFile();
			// 最初に開いたときに、覚えておいたフォルダとファイルの一覧を読む
			if (!m_isFileListLoaded)
			{
				m_folders.Load();
				RefreshEntries(file);
				m_isFileListLoaded = true;
				m_lastRefreshTime = ImGui::GetTime();
			}
			// 開いている間は、少しごとにフォルダを見直す（ほかのビルドで遊んで増えたリプレイも、ゲームを閉じずに出る）
			// 読んだファイルの中身は覚えているので、増えた・変わったファイルだけ読む
			if (ImGui::GetTime() - m_lastRefreshTime >= AUTO_REFRESH_INTERVAL)
			{
				RefreshEntries(file);
				m_lastRefreshTime = ImGui::GetTime();
			}

			DrawFolders(file);
			ImGui::Separator();
			DrawFileTable(replay);

			if (!m_message.empty())
			{
				ImGui::TextColored(WARNING_COLOR, "%s", m_message.c_str());
			}
			ImGui::TreePop();
		}


		void ReplayEditor::DrawFolders(const ReplayFile& file)
		{
			ImGui::TextUnformatted("Folders (all builds on this PC save to folder 0)");
			const std::vector<std::filesystem::path>& folders = m_folders.GetFolders();
			int removeIndex = -1;
			for (int i = 0; i < static_cast<int>(folders.size()); ++i)
			{
				const std::filesystem::path& folder = folders[static_cast<std::size_t>(i)];
				std::error_code error;
				const bool exists = std::filesystem::is_directory(folder, error);
				// 場所はフルパスで出す（どのフォルダか分かるように）
				const std::string label = std::to_string(i) + ": " + std::filesystem::absolute(folder, error).u8string();
				ImGui::PushID(i);
				// エクスプローラーで開く（ほかの PC のリプレイをここに入れれば、一覧に出る）
				ImGui::BeginDisabled(!exists);
				if (ImGui::SmallButton("Open"))
				{
					core::OpenInExplorer(folder);
				}
				ImGui::EndDisabled();
				ImGui::SameLine();
				if (m_folders.CanRemove(i))
				{
					if (ImGui::SmallButton("Remove"))
					{
						removeIndex = i;
					}
				}
				else
				{
					ImGui::TextDisabled(i == 0 ? "(save)" : "(old)");
				}
				ImGui::SameLine();
				if (exists)
				{
					ImGui::TextUnformatted(label.c_str());
				}
				else
				{
					ImGui::TextColored(WARNING_COLOR, "%s  (not found)", label.c_str());
				}
				ImGui::PopID();
			}
			if (removeIndex >= 0)
			{
				m_folders.Remove(removeIndex);
				RefreshEntries(file);
			}

			// ほかの PC のリプレイのフォルダを足す（ふつうは「Open」で 0 番のフォルダにファイルを入れればよいので、使わなくてもよい）
			// フォルダの場所を書いて足す（エクスプローラーのアドレス欄をコピーして、Ctrl+V で貼れる）
			ImGui::SetNextItemWidth(-120.0f);
			ImGui::InputTextWithHint("##folder", "Paste a folder path (e.g. C:/Game/Replay)", m_folderInput.data(), m_folderInput.size());
			ImGui::SameLine();
			if (ImGui::Button("Add Folder"))
			{
				const std::filesystem::path folder = std::filesystem::u8path(std::string(m_folderInput.data()));
				std::error_code error;
				if (!std::filesystem::is_directory(folder, error))
				{
					m_message = "Folder not found.";
				}
				else
				{
					m_message = m_folders.Add(folder) ? "" : "The folder is already in the list.";
					m_folderInput.fill('\0');
					RefreshEntries(file);
				}
			}

			// ファイルを選んで、そのフォルダを足す（フォルダの中の全部のリプレイが一覧に出る）
			if (ImGui::Button("Open File..."))
			{
				core::OpenFileRequest request;
				request.title = L"リプレイのファイルを選ぶ（そのフォルダが一覧に入ります）";
				request.filterName = L"リプレイ (*.json)";
				request.filterPattern = L"*.json";
				request.initialFolder = folders.back();
				if (const std::optional<std::filesystem::path> path = core::ShowOpenFileDialog(request))
				{
					m_folders.Add(path->parent_path());
					RefreshEntries(file);
					// 選んだファイルを、一覧でも選んだ状態にする
					m_selectedEntry = -1;
					for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
					{
						std::error_code error;
						if (std::filesystem::equivalent(m_entries[static_cast<std::size_t>(i)].path, *path, error))
						{
							m_selectedEntry = i;
						}
					}
					m_stageFilter.clear();
					m_message = m_selectedEntry >= 0 ? "" : "The file is not a replay.";
				}
			}
			ImGui::SetItemTooltip("Choose a replay file. Its folder is added to the list and remembered.");
		}


		void ReplayEditor::DrawFileTable(ReplaySystem& replay)
		{
			if (ImGui::Button("Refresh"))
			{
				RefreshEntries(replay.GetFile());
			}
			ImGui::SameLine();

			// ステージで絞る
			ImGui::SetNextItemWidth(160.0f);
			if (ImGui::BeginCombo("Stage", m_stageFilter.empty() ? "All" : m_stageFilter.c_str()))
			{
				if (ImGui::Selectable("All", m_stageFilter.empty()))
				{
					m_stageFilter.clear();
				}
				std::vector<std::string> stageNames;
				for (const FileEntry& entry : m_entries)
				{
					if (std::find(stageNames.begin(), stageNames.end(), entry.summary.stageName) == stageNames.end())
					{
						stageNames.push_back(entry.summary.stageName);
					}
				}
				std::sort(stageNames.begin(), stageNames.end());
				for (const std::string& name : stageNames)
				{
					if (ImGui::Selectable(name.c_str(), m_stageFilter == name))
					{
						m_stageFilter = name;
					}
				}
				ImGui::EndCombo();
			}
			ImGui::SameLine();
			ImGui::Text("%d files", static_cast<int>(m_entries.size()));

			if (m_entries.empty())
			{
				ImGui::TextUnformatted("No replay files in the folders.");
				return;
			}

			// 一覧の表（ダブルクリックで再生）
			constexpr ImGuiTableFlags TABLE_FLAGS = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg
				| ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit;
			const ImVec2 tableSize(0.0f, ImGui::GetTextLineHeightWithSpacing() * FILE_TABLE_ROWS);
			int playIndex = -1;
			if (ImGui::BeginTable("ReplayFileTable", 7, TABLE_FLAGS, tableSize))
			{
				ImGui::TableSetupScrollFreeze(0, 1);
				ImGui::TableSetupColumn("Date");
				ImGui::TableSetupColumn("Stage");
				ImGui::TableSetupColumn("Time");
				ImGui::TableSetupColumn("Deaths");
				ImGui::TableSetupColumn("TimeUp");
				ImGui::TableSetupColumn("Result");
				ImGui::TableSetupColumn("Folder: File", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
				{
					const FileEntry& entry = m_entries[static_cast<std::size_t>(i)];
					if (!m_stageFilter.empty() && entry.summary.stageName != m_stageFilter)
					{
						continue;
					}
					ImGui::PushID(i);
					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					char dateText[32] = {};
					std::strftime(dateText, sizeof(dateText), "%m/%d %H:%M:%S", &entry.summary.recordedTime);
					if (ImGui::Selectable(dateText, i == m_selectedEntry, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
					{
						m_selectedEntry = i;
						if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
						{
							playIndex = i;
						}
					}
					ImGui::TableNextColumn();
					ImGui::TextUnformatted(entry.summary.stageName.c_str());
					ImGui::TableNextColumn();
					ImGui::TextUnformatted(FormatTime(entry.summary.totalTime).c_str());
					ImGui::TableNextColumn();
					ImGui::Text("%d", entry.summary.deathCount);
					ImGui::TableNextColumn();
					ImGui::Text("%d", entry.summary.timeUpCount);
					ImGui::TableNextColumn();
					ImGui::TextUnformatted(entry.summary.isCleared ? "Clear" : "-");
					if (entry.summary.isDebugEdited)
					{
						ImGui::SameLine();
						ImGui::TextColored(WARNING_COLOR, "(debug)");
					}
					ImGui::TableNextColumn();
					// どのフォルダか（上のフォルダの一覧の番号）と、ファイルの名前
					const std::string place = std::to_string(entry.folderIndex) + ": " + entry.path.filename().u8string();
					ImGui::TextUnformatted(place.c_str());
					ImGui::PopID();
				}
				ImGui::EndTable();
			}
			// 表を描き終わってから再生する（再生を頼むと、次のフレームでシーンが作り直される）
			if (playIndex >= 0)
			{
				PlaySelected(replay);
			}

			ImGui::BeginDisabled(m_selectedEntry < 0);
			if (ImGui::Button("Play Selected"))
			{
				PlaySelected(replay);
			}
			ImGui::EndDisabled();
			ImGui::SameLine();
			ImGui::TextDisabled("(or double-click a row)");
		}


		void ReplayEditor::RefreshEntries(const ReplayFile& file)
		{
			// 選んでいたファイルは、読み直したあとも選んだままにする
			const std::filesystem::path selectedPath = (m_selectedEntry >= 0 && m_selectedEntry < static_cast<int>(m_entries.size()))
				? m_entries[static_cast<std::size_t>(m_selectedEntry)].path
				: std::filesystem::path();

			m_entries.clear();
			const std::vector<std::filesystem::path>& folders = m_folders.GetFolders();
			for (int folderIndex = 0; folderIndex < static_cast<int>(folders.size()); ++folderIndex)
			{
				for (const std::filesystem::path& path : file.ListFiles(folders[static_cast<std::size_t>(folderIndex)]))
				{
					// リプレイでない JSON は出さない
					if (const std::optional<ReplaySummary> summary = file.LoadSummary(path))
					{
						FileEntry entry;
						entry.path = path;
						entry.summary = *summary;
						entry.folderIndex = folderIndex;
						m_entries.push_back(entry);
					}
				}
			}
			// 遊び始めた日時の新しい順
			std::sort(m_entries.begin(), m_entries.end(), [](const FileEntry& a, const FileEntry& b)
				{
					std::tm timeA = a.summary.recordedTime;
					std::tm timeB = b.summary.recordedTime;
					return std::mktime(&timeA) > std::mktime(&timeB);
				});

			m_selectedEntry = -1;
			for (int i = 0; i < static_cast<int>(m_entries.size()); ++i)
			{
				if (!selectedPath.empty() && m_entries[static_cast<std::size_t>(i)].path == selectedPath)
				{
					m_selectedEntry = i;
				}
			}
		}


		void ReplayEditor::PlaySelected(ReplaySystem& replay)
		{
			if (m_selectedEntry < 0 || m_selectedEntry >= static_cast<int>(m_entries.size()))
			{
				return;
			}
			const bool isLoaded = replay.PlayFile(m_entries[static_cast<std::size_t>(m_selectedEntry)].path);
			m_message = isLoaded ? "" : "Could not read the file.";
		}
	}
}
