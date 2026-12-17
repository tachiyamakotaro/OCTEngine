/**
 * @file ReplayFile.h
 * @brief リプレイのファイル（どこに・どう書くか、どう読むか だけ）
 * @details 「何を記録するか」は ReplayData、「どのファイルにどう書くか」はこのクラス、と分けている（PlayLogFile と同じ分け方）。
 *
 *          ファイルは ドキュメント/RaySeeker/Replay/Replay_年月日_時分秒_ステージ名.json（フォルダがなければ作る）。
 *          どこから・どのビルドで起動しても同じフォルダに書くので、同じ PC で遊んだリプレイは全部ここに集まる
 *          （ほかのビルドで遊んだリプレイも、パスを指定しなくてもそのまま一覧に出る）。
 *          ドキュメントフォルダが取れないときは、今まで通り実行したフォルダの下の Replay に書く。
 *          読むほうは、どのフォルダのファイルでも読める（ほかの PC で遊んだリプレイも見られるように）。
 *          VS から実行したときは作業ディレクトリ（Game フォルダ）の下にできる。
 *          同じ名前のファイルがもうあれば _2、_3 … を付けて、前のファイルを消さないようにする。
 *          ステージの JSON と同じく BOM なしで書く（中身は英数字だけ）。読むときは BOM があっても読める。
 */
#pragma once
#include "Source/Replay/ReplayData.h"
#include <filesystem>
#include <map>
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
			 * @return 書いたファイルの場所（書けなければ空）。同じ記録を書き直すときは、この場所に Overwrite する
			 */
			std::optional<std::filesystem::path> SaveAsNewFile(const ReplayData& data) const;
			/**
			 * @brief 前に書いたファイルを、今の記録で書き直す（同じ記録が死亡のたびに伸びていくので、ファイルを増やさない）
			 * @return 書けたら true
			 */
			bool Overwrite(const std::filesystem::path& path, const ReplayData& data) const;
			/**
			 * @brief ファイルを読む
			 * @param path ファイルの場所（ほかの PC・ほかのフォルダのファイルでもよい。日本語のフォルダ名でも読める）
			 * @return 読めなければ空
			 */
			std::optional<ReplayData> Load(const std::filesystem::path& path) const;
			/**
			 * @brief ファイルの中身の要約（ステージ・日時・長さ・死亡回数など。一覧に出す用）
			 * @details 一覧を出すたびに全部のファイルを読むと遅いので、読んだ要約は覚えておく
			 *          （ファイルの更新日時が変わったら読み直す）
			 * @return リプレイのファイルでなければ空
			 */
			std::optional<ReplaySummary> LoadSummary(const std::filesystem::path& path) const;
			/** folder の中の JSON のファイルの一覧（サブフォルダは見ない） */
			std::vector<std::filesystem::path> ListFiles(const std::filesystem::path& folder) const;
			/** このゲームがリプレイを書き出すフォルダ（ドキュメント/RaySeeker/Replay。どのビルドでも同じ） */
			static std::filesystem::path GetSaveFolder();
			/** 前に書き出していたフォルダ（実行したフォルダの下の Replay。前のファイルも一覧に出すため） */
			static std::filesystem::path GetOldSaveFolder();


		private:
			/** 覚えておく要約（ファイルの更新日時と一緒に） */
			struct CachedSummary
			{
				std::filesystem::file_time_type writeTime;
				std::optional<ReplaySummary> summary;
			};


		private:
			/** まだないファイルの場所を決める（同じ名前があれば _2、_3 … を付ける） */
			std::filesystem::path MakeNewPath(const ReplayData& data) const;
			/** path に書く（前の中身は消える） */
			bool WriteFile(const std::filesystem::path& path, const ReplayData& data) const;


		private:
			/** 読んだ要約（ファイルの場所ごと） */
			mutable std::map<std::filesystem::path, CachedSummary> m_summaryCache;
		};
	}
}
