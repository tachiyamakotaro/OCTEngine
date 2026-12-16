/**
 * @file ReplayFile.h
 * @brief リプレイのファイル（どこに・どう書くか、どう読むか だけ）
 * @details 「何を記録するか」は ReplayData、「どのファイルにどう書くか」はこのクラス、と分けている（PlayLogFile と同じ分け方）。
 *
 *          ファイルは Replay/Replay_年月日_時分秒_ステージ名.json（実行したフォルダの下。フォルダがなければ作る）。
 *          VS から実行したときは作業ディレクトリ（Game フォルダ）の下にできる。
 *          同じ名前のファイルがもうあれば _2、_3 … を付けて、前のファイルを消さないようにする。
 *          ステージの JSON と同じく BOM なしで書く（中身は英数字だけ）。読むときは BOM があっても読める。
 */
#pragma once
#include "Source/Replay/ReplayData.h"
#include <optional>
#include <string>
#include <vector>


namespace app
{
	namespace replay
	{
		/**
		 * @brief リプレイのファイル
		 */
		class ReplayFile
		{
		public:
			/**
			 * @brief 新しいファイルを作って書き出す（今までのファイルは消さない）
			 * @return 書けたら true
			 */
			bool SaveAsNewFile(const ReplayData& data) const;
			/**
			 * @brief ファイルを読む
			 * @param path ListFiles が返した場所
			 * @return 読めなければ空
			 */
			std::optional<ReplayData> Load(const std::string& path) const;
			/** リプレイのファイルの一覧（新しい順） */
			std::vector<std::string> ListFiles() const;


		private:
			/** まだないファイルの場所を決める（同じ名前があれば _2、_3 … を付ける） */
			std::string MakeNewPath(const ReplayData& data) const;
		};
	}
}
