/**
 * @file ReplayFile.cpp
 * @brief リプレイのファイル
 */
#include "stdafx.h"
#include "ReplayFile.h"
#include "Source/Core/FileDialog.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>


namespace app
{
	namespace replay
	{
		namespace
		{
			/** ドキュメントフォルダの下の、リプレイを置く場所 */
			const wchar_t* const DOCUMENTS_SUB_FOLDER = L"RaySeeker/Replay";
			/** 前に書き出していたフォルダ（実行したフォルダからの場所） */
			const char* const OLD_REPLAY_FOLDER = "Replay";
			/** ファイルの名前の始まりと拡張子 */
			const char* const FILE_PREFIX = "Replay_";
			const char* const FILE_EXTENSION = ".json";
			/** UTF-8 の BOM */
			const char UTF8_BOM[] = "\xEF\xBB\xBF";
		}


		std::optional<std::filesystem::path> ReplayFile::SaveAsNewFile(const ReplayData& data) const
		{
			// フォルダがなければ作る（MakeNewPath が同じ名前のファイルを探すので、先に作る）
			std::error_code error;
			std::filesystem::create_directories(GetSaveFolder(), error);

			// 場所は std::filesystem::path のまま使う（ユーザー名などに日本語が入っていても書けるように）
			const std::filesystem::path path = MakeNewPath(data);
			if (!WriteFile(path, data))
			{
				return std::nullopt;
			}
			return path;
		}


		bool ReplayFile::Overwrite(const std::filesystem::path& path, const ReplayData& data) const
		{
			return WriteFile(path, data);
		}


		bool ReplayFile::WriteFile(const std::filesystem::path& path, const ReplayData& data) const
		{
			std::ofstream file(path, std::ios::binary | std::ios::trunc);
			if (!file)
			{
				OutputDebugStringA(("[Replay] ファイルを作れませんでした: " + path.u8string() + "\n").c_str());
				return false;
			}
			std::ostringstream text;
			data.WriteTo(text);
			const std::string body = text.str();
			file.write(body.data(), static_cast<std::streamsize>(body.size()));
			OutputDebugStringA(("[Replay] 書き出しました: " + path.u8string() + "\n").c_str());
			return static_cast<bool>(file);
		}


		std::optional<ReplayData> ReplayFile::Load(const std::filesystem::path& path) const
		{
			std::ifstream file(path, std::ios::binary);
			if (!file)
			{
				return std::nullopt;
			}
			// BOM があれば飛ばす（メモ帳で保存し直したファイルでも読めるように）
			char bom[3] = {};
			file.read(bom, sizeof(bom));
			const bool hasBom = file.gcount() == 3 && bom[0] == UTF8_BOM[0] && bom[1] == UTF8_BOM[1] && bom[2] == UTF8_BOM[2];
			if (!hasBom)
			{
				file.clear();
				file.seekg(0);
			}
			std::optional<ReplayData> data = ReplayData::ReadFrom(file);
			if (!data)
			{
				OutputDebugStringA(("[Replay] リプレイのファイルではありません: " + path.u8string() + "\n").c_str());
			}
			return data;
		}


		std::optional<ReplaySummary> ReplayFile::LoadSummary(const std::filesystem::path& path) const
		{
			std::error_code error;
			const std::filesystem::file_time_type writeTime = std::filesystem::last_write_time(path, error);
			if (error)
			{
				return std::nullopt;
			}
			// 前に読んだときから変わっていなければ、覚えておいた要約を使う
			const auto found = m_summaryCache.find(path);
			if (found != m_summaryCache.end() && found->second.writeTime == writeTime)
			{
				return found->second.summary;
			}

			const std::optional<ReplayData> data = Load(path);
			CachedSummary cached;
			cached.writeTime = writeTime;
			if (data)
			{
				cached.summary = data->Summarize();
			}
			m_summaryCache[path] = cached;
			return cached.summary;
		}


		std::vector<std::filesystem::path> ReplayFile::ListFiles(const std::filesystem::path& folder) const
		{
			std::vector<std::filesystem::path> paths;
			std::error_code error;
			if (!std::filesystem::is_directory(folder, error))
			{
				return paths;
			}
			// 名前を変えたファイルも見られるように、JSON なら全部出す（リプレイでないファイルは LoadSummary で外れる）
			for (const auto& entry : std::filesystem::directory_iterator(folder, error))
			{
				if (entry.is_regular_file(error) && entry.path().extension() == FILE_EXTENSION)
				{
					paths.push_back(entry.path());
				}
			}
			return paths;
		}


		std::filesystem::path ReplayFile::GetSaveFolder()
		{
			// 1回だけ調べて覚えておく（ドキュメントフォルダは、ゲームを動かしている間は変わらない）
			static const std::filesystem::path folder = []()
				{
					const std::optional<std::filesystem::path> documents = core::GetDocumentsFolder();
					return documents ? (*documents / DOCUMENTS_SUB_FOLDER) : GetOldSaveFolder();
				}();
			return folder;
		}


		std::filesystem::path ReplayFile::GetOldSaveFolder()
		{
			return std::filesystem::path(OLD_REPLAY_FOLDER);
		}


		std::filesystem::path ReplayFile::MakeNewPath(const ReplayData& data) const
		{
			char dateText[32] = {};
			std::strftime(dateText, sizeof(dateText), "%Y%m%d_%H%M%S", &data.GetRecordedTime());
			const std::string baseName = std::string(FILE_PREFIX) + dateText + "_" + data.GetStageName();
			const std::filesystem::path folder = GetSaveFolder();

			// 同じ秒に始めた記録があっても上書きしないように、番号を付ける
			std::filesystem::path path = folder / (baseName + FILE_EXTENSION);
			for (int number = 2; std::filesystem::exists(path); ++number)
			{
				path = folder / (baseName + "_" + std::to_string(number) + FILE_EXTENSION);
			}
			return path;
		}
	}
}
