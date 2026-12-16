/**
 * @file ReplayFile.cpp
 * @brief リプレイのファイル
 */
#include "stdafx.h"
#include "ReplayFile.h"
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
			/** リプレイを置くフォルダ（実行したフォルダからの場所） */
			const char* const REPLAY_FOLDER = "Replay";
			/** ファイルの名前の始まりと拡張子 */
			const char* const FILE_PREFIX = "Replay_";
			const char* const FILE_EXTENSION = ".json";
			/** UTF-8 の BOM */
			const char UTF8_BOM[] = "\xEF\xBB\xBF";
		}


		bool ReplayFile::SaveAsNewFile(const ReplayData& data) const
		{
			// フォルダがなければ作る（MakeNewPath が同じ名前のファイルを探すので、先に作る）
			std::error_code error;
			std::filesystem::create_directories(REPLAY_FOLDER, error);

			const std::string path = MakeNewPath(data);
			std::ofstream file(path, std::ios::binary | std::ios::trunc);
			if (!file)
			{
				OutputDebugStringA(("[Replay] ファイルを作れませんでした: " + path + "\n").c_str());
				return false;
			}
			std::ostringstream text;
			data.WriteTo(text);
			const std::string body = text.str();
			file.write(body.data(), static_cast<std::streamsize>(body.size()));
			OutputDebugStringA(("[Replay] 書き出しました: " + path + "\n").c_str());
			return static_cast<bool>(file);
		}


		std::optional<ReplayData> ReplayFile::Load(const std::string& path) const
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
				OutputDebugStringA(("[Replay] リプレイのファイルではありません: " + path + "\n").c_str());
			}
			return data;
		}


		std::vector<std::string> ReplayFile::ListFiles() const
		{
			std::vector<std::string> paths;
			std::error_code error;
			if (!std::filesystem::is_directory(REPLAY_FOLDER, error))
			{
				return paths;
			}
			for (const auto& entry : std::filesystem::directory_iterator(REPLAY_FOLDER, error))
			{
				const std::string name = entry.path().filename().string();
				const bool isReplay = entry.is_regular_file()
					&& name.rfind(FILE_PREFIX, 0) == 0
					&& entry.path().extension() == FILE_EXTENSION;
				if (isReplay)
				{
					paths.push_back(std::string(REPLAY_FOLDER) + "/" + name);
				}
			}
			// 名前に日時が入っているので、名前の逆順＝新しい順
			std::sort(paths.rbegin(), paths.rend());
			return paths;
		}


		std::string ReplayFile::MakeNewPath(const ReplayData& data) const
		{
			char dateText[32] = {};
			std::strftime(dateText, sizeof(dateText), "%Y%m%d_%H%M%S", &data.GetRecordedTime());
			const std::string basePath = std::string(REPLAY_FOLDER) + "/" + FILE_PREFIX + dateText + "_" + data.GetStageName();

			// 同じ秒に始めた記録があっても上書きしないように、番号を付ける
			std::string path = basePath + FILE_EXTENSION;
			for (int number = 2; std::filesystem::exists(path); ++number)
			{
				path = basePath + "_" + std::to_string(number) + FILE_EXTENSION;
			}
			return path;
		}
	}
}
