#pragma once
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
			/** 再生中は画面の上に「REPLAY」と再生の位置を出す（デバッグウィンドウを閉じていても出す） */
			void DrawOverlay() const;

		private:
			/** 記録中：今のステージの記録と、再生のボタン */
			void DrawRecording(ReplaySystem& replay);
			/** 再生中：再生の位置・一時停止・速さ・出来事へ飛ぶ・やめる */
			void DrawPlayback(ReplaySystem& replay);
			/** ファイルの一覧から選んで再生する */
			void DrawFiles(ReplaySystem& replay);

		private:
			/** ファイルの一覧（Refresh を押したときに読み直す） */
			std::vector<std::string> m_files;
			/** 選んでいるファイルの番号 */
			int m_selectedFile = 0;
			/** 一覧を一度でも読んだか（最初に開いたときに読む） */
			bool m_isFileListLoaded = false;
			/** ファイルが読めなかったときのメッセージ */
			std::string m_message;
		};
	}
}
