/**
 * @file ReplayFolderList.h
 * @brief リプレイを探すフォルダの一覧（ゲームを閉じても覚えておく）
 * @details ・はじめから入っているフォルダ（外せない）
 *              0 番：このゲームが書き出すフォルダ（ドキュメント/RaySeeker/Replay。どのビルドでも同じなので、同じ PC で遊んだリプレイは全部ここ）
 *              1 番：前に書き出していたフォルダ（実行したフォルダの下の Replay）。あるときだけ（前のリプレイも見られるように）
 *          ・ほかの PC で遊んだリプレイのフォルダを足すと、その中のリプレイも一覧に出る
 *          ・足したフォルダは Save/replay_folders.json に書いておき、次にゲームを起動したときも使う
 *            （ゲームを閉じるたびに、見たいリプレイが一覧から消えないように）
 *
 *          ファイルの形
 *              { "folders": ["Replay", "C:/Users/.../Replay"] }
 *          場所は UTF-8 で書く（日本語のフォルダ名でも読める）。
 */
#pragma once
#include <filesystem>
#include <vector>


namespace app
{
	namespace replay
	{
		/**
		 * @brief リプレイを探すフォルダの一覧
		 */
		class ReplayFolderList
		{
		public:
			ReplayFolderList();
			~ReplayFolderList() = default;

			/** 覚えておいたフォルダを読む（ファイルがなければ、このゲームが書き出すフォルダだけ） */
			void Load();
			/**
			 * @brief フォルダを足す（すでにあれば足さない）。足したら覚えておく
			 * @return 足したら true（同じフォルダがある・空のときは false）
			 */
			bool Add(const std::filesystem::path& folder);
			/** index 番目のフォルダを外す（はじめから入っているフォルダは外さない）。外したら覚えておく */
			void Remove(int index);
			/** フォルダの一覧 */
			const std::vector<std::filesystem::path>& GetFolders() const { return m_folders; }
			/** index 番目のフォルダを外せるか（はじめから入っているフォルダは外せない） */
			bool CanRemove(int index) const;
			/** index 番目のフォルダが、はじめから入っているフォルダか */
			bool IsBuiltIn(int index) const { return index >= 0 && index < m_builtInCount; }

		private:
			/** 今の一覧を書いておく */
			void Save() const;
			/** はじめから入っているフォルダだけにする */
			void ResetToBuiltIn();
			/** 同じフォルダか（書き方が違っても、同じ場所なら同じ） */
			static bool IsSameFolder(const std::filesystem::path& a, const std::filesystem::path& b);

		private:
			/** フォルダの一覧（はじめから入っているフォルダが先） */
			std::vector<std::filesystem::path> m_folders;
			/** はじめから入っているフォルダの数 */
			int m_builtInCount;
		};
	}
}
