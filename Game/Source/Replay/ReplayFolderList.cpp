/**
 * @file ReplayFolderList.cpp
 * @brief リプレイを探すフォルダの一覧
 */
#include "stdafx.h"
#include "ReplayFolderList.h"
#include "Source/Replay/ReplayFile.h"
#include "nlohmann/json.hpp"
#include <fstream>


namespace app
{
	namespace replay
	{
		namespace
		{
			/** 一覧を書いておくファイル（セーブと同じ Save フォルダ） */
			const char* const SETTINGS_FOLDER = "Save";
			const char* const SETTINGS_PATH = "Save/replay_folders.json";
		}


		ReplayFolderList::ReplayFolderList()
			: m_folders()
			, m_builtInCount(0)
		{
			ResetToBuiltIn();
		}


		void ReplayFolderList::ResetToBuiltIn()
		{
			m_folders = { ReplayFile::GetSaveFolder() };
			// 前に書き出していたフォルダ（あれば。前のリプレイも見られるように）
			const std::filesystem::path oldFolder = ReplayFile::GetOldSaveFolder();
			std::error_code error;
			if (std::filesystem::is_directory(oldFolder, error) && !IsSameFolder(oldFolder, m_folders.front()))
			{
				m_folders.push_back(oldFolder);
			}
			m_builtInCount = static_cast<int>(m_folders.size());
		}


		void ReplayFolderList::Load()
		{
			ResetToBuiltIn();

			std::ifstream file(SETTINGS_PATH, std::ios::binary);
			if (!file)
			{
				return;
			}
			// 形が違うファイルでも止まらないように、例外を出さずに読む
			const nlohmann::json root = nlohmann::json::parse(file, nullptr, false, true);
			if (root.is_discarded() || !root.contains("folders") || !root["folders"].is_array())
			{
				return;
			}
			for (const nlohmann::json& node : root["folders"])
			{
				if (!node.is_string())
				{
					continue;
				}
				const std::filesystem::path folder = std::filesystem::u8path(node.get<std::string>());
				// はじめから入っているフォルダ・前に足したのと同じフォルダは足さない
				bool isDuplicate = false;
				for (const std::filesystem::path& existing : m_folders)
				{
					isDuplicate = isDuplicate || IsSameFolder(existing, folder);
				}
				if (!folder.empty() && !isDuplicate)
				{
					m_folders.push_back(folder);
				}
			}
		}


		bool ReplayFolderList::Add(const std::filesystem::path& folder)
		{
			if (folder.empty())
			{
				return false;
			}
			for (const std::filesystem::path& existing : m_folders)
			{
				if (IsSameFolder(existing, folder))
				{
					return false;
				}
			}
			m_folders.push_back(folder);
			Save();
			return true;
		}


		void ReplayFolderList::Remove(const int index)
		{
			if (!CanRemove(index))
			{
				return;
			}
			m_folders.erase(m_folders.begin() + index);
			Save();
		}


		bool ReplayFolderList::CanRemove(const int index) const
		{
			// はじめから入っているフォルダは外さない
			return index >= m_builtInCount && index < static_cast<int>(m_folders.size());
		}


		void ReplayFolderList::Save() const
		{
			nlohmann::json folders = nlohmann::json::array();
			// はじめから入っているフォルダはいつも入るので、足したフォルダだけ書く
			for (std::size_t i = static_cast<std::size_t>(m_builtInCount); i < m_folders.size(); ++i)
			{
				folders.push_back(m_folders[i].u8string());
			}
			nlohmann::json root;
			root["folders"] = folders;

			std::error_code error;
			std::filesystem::create_directories(SETTINGS_FOLDER, error);
			std::ofstream file(SETTINGS_PATH, std::ios::binary | std::ios::trunc);
			if (!file)
			{
				OutputDebugStringA("[Replay] フォルダの一覧を書けませんでした\n");
				return;
			}
			file << root.dump(1, '\t') << '\n';
		}


		bool ReplayFolderList::IsSameFolder(const std::filesystem::path& a, const std::filesystem::path& b)
		{
			std::error_code error;
			const bool isSame = std::filesystem::equivalent(a, b, error);
			if (!error)
			{
				return isSame;
			}
			// どちらかがまだない（消えた）フォルダなら、書き方を整えてくらべる
			return std::filesystem::absolute(a, error).lexically_normal() == std::filesystem::absolute(b, error).lexically_normal();
		}
	}
}
