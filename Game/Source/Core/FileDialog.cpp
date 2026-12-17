/**
 * @file FileDialog.cpp
 * @brief Windows の「ファイルを開く」画面
 */
#include "stdafx.h"
#include "FileDialog.h"
#include <commdlg.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <thread>
#include <vector>


namespace app
{
	namespace core
	{
		namespace
		{
			/** 選んだファイルの場所を入れる文字数（長い場所でも入るように） */
			constexpr DWORD PATH_BUFFER_LENGTH = 4096;

			/**
			 * @brief 「ファイルを開く」画面を出す（このスレッドで。シングルスレッドの COM にしてから呼ぶ）
			 */
			std::optional<std::filesystem::path> ShowDialogOnThisThread(const OpenFileRequest& request)
			{
				// 種類の指定は「名前\0形\0\0」の並び
				std::wstring filter = request.filterName;
				filter.push_back(L'\0');
				filter += request.filterPattern;
				filter.push_back(L'\0');
				filter.push_back(L'\0');

				std::vector<wchar_t> pathBuffer(PATH_BUFFER_LENGTH, L'\0');
				const std::wstring initialFolder = request.initialFolder.empty()
					? std::wstring()
					: std::filesystem::absolute(request.initialFolder).wstring();

				OPENFILENAMEW dialog = {};
				dialog.lStructSize = sizeof(dialog);
				// ゲームの画面は別のスレッドで待っているので、持ち主にはしない（持ち主にすると、待っている画面に知らせを送って止まってしまう）
				dialog.hwndOwner = nullptr;
				dialog.lpstrFilter = filter.c_str();
				dialog.lpstrFile = pathBuffer.data();
				dialog.nMaxFile = PATH_BUFFER_LENGTH;
				dialog.lpstrInitialDir = initialFolder.empty() ? nullptr : initialFolder.c_str();
				dialog.lpstrTitle = request.title.c_str();
				// OFN_NOCHANGEDIR：選んだフォルダにゲームの作業フォルダを変えない（Assets などの読み込みが失敗しないように）
				dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;

				if (!GetOpenFileNameW(&dialog))
				{
					return std::nullopt;
				}
				return std::filesystem::path(pathBuffer.data());
			}
		}


		std::optional<std::filesystem::path> ShowOpenFileDialog(const OpenFileRequest& request)
		{
			std::optional<std::filesystem::path> result;
			// 別のスレッドで、シングルスレッドの COM にしてから出す（閉じるまで待つ）
			std::thread worker([&request, &result]()
				{
					const HRESULT initResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
					result = ShowDialogOnThisThread(request);
					if (SUCCEEDED(initResult))
					{
						CoUninitialize();
					}
				});
			worker.join();
			return result;
		}


		std::optional<std::filesystem::path> GetDocumentsFolder()
		{
			PWSTR folder = nullptr;
			const HRESULT result = SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &folder);
			std::optional<std::filesystem::path> path;
			if (SUCCEEDED(result) && folder != nullptr)
			{
				path = std::filesystem::path(folder);
			}
			// 取れなかったときも、もらった場所は返す決まり
			CoTaskMemFree(folder);
			return path;
		}


		void OpenInExplorer(const std::filesystem::path& folder)
		{
			std::error_code error;
			const std::filesystem::path absolute = std::filesystem::absolute(folder, error);
			ShellExecuteW(nullptr, L"open", absolute.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		}
	}
}
