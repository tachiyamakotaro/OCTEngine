#pragma once
#include "Source/Replay/ReplayData.h"
#include "Source/Replay/ReplayFolderList.h"
#include <array>
#include <filesystem>
#include <string>
#include <vector>


/**
 * @file ReplayEditor.h
 * @brief リプレイを見る・操作する ImGui（デバッグウィンドウの「Replay」の中身）
 */
namespace app
{
	namespace replay
	{
		class ReplaySystem;
		class ReplayFile;


		/**
		 * @brief リプレイを見る・操作する ImGui
		 * @details ・ReplaySystem は ImGui を使わない。ImGui の項目はこのクラスにまとめる（CameraEditor などと同じ）
		 *          ・ウィンドウは作らない（Begin / End はしない）。デバッグウィンドウの中で呼ぶ
		 *          ・ボタンは ReplaySystem に「再生して」「止めて」と命じるだけ。シーンの作り直しは DebugScene がする
		 */
		class ReplayEditor
		{
		public:
			ReplayEditor() = default;
			~ReplayEditor() = default;

			/** 項目を描く（デバッグウィンドウの中で呼ぶ） */
			void Draw();
			/** 再生中は画面の左上（「● リプレイ中」の下）に、速さと再生の位置を出す（デバッグウィンドウを閉じていても出す） */
			void DrawOverlay() const;

		private:
			/** 記録中：今のステージの記録と、再生のボタン */
			void DrawRecording(ReplaySystem& replay);
			/** 再生中：再生の位置・一時停止・速さ・出来事へ飛ぶ・やめる */
			void DrawPlayback(ReplaySystem& replay);
			/** ファイルの一覧から選んで再生する（探すフォルダ・一覧の表・再生のボタン） */
			void DrawFiles(ReplaySystem& replay);
			/** 探すフォルダ（足す・外す・ファイルを選んで足す） */
			void DrawFolders(const ReplayFile& file);
			/** ファイルの一覧の表（日時・ステージ・長さ・死亡回数など。ダブルクリックで再生） */
			void DrawFileTable(ReplaySystem& replay);
			/** 全部のフォルダのファイルを読み直す（新しい順に並べる） */
			void RefreshEntries(const ReplayFile& file);
			/** 選んでいるファイルを再生する */
			void PlaySelected(ReplaySystem& replay);

		private:
			/** 一覧の1行 */
			struct FileEntry
			{
				/** ファイルの場所 */
				std::filesystem::path path;
				/** 中身の要約 */
				ReplaySummary summary;
				/** どのフォルダのファイルか（m_folders の番号） */
				int folderIndex = 0;
			};

		private:
			/** 探すフォルダ（ゲームを閉じても覚えておく） */
			ReplayFolderList m_folders;
			/** ファイルの一覧（新しい順。Refresh・フォルダを足したときに読み直す） */
			std::vector<FileEntry> m_entries;
			/** 選んでいるファイル（m_entries の番号。-1 なら選んでいない） */
			int m_selectedEntry = -1;
			/** 出すステージ（空なら全部） */
			std::string m_stageFilter;
			/** 一覧を一度でも読んだか（最初に開いたときに読む） */
			bool m_isFileListLoaded = false;
			/** 最後にフォルダを見直した時刻（ImGui の時刻。秒） */
			double m_lastRefreshTime = 0.0;
			/** 足すフォルダの入力欄 */
			std::array<char, 512> m_folderInput = {};
			/** 操作の結果のメッセージ */
			std::string m_message;
		};
	}
}
