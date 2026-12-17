/**
 * @file FileDialog.h
 * @brief Windows のファイル・フォルダまわり（「ファイルを開く」画面・ドキュメントフォルダ・エクスプローラーで開く）
 * @details ・画面を出している間はゲームが止まる（閉じたら続きから動く）
 *          ・日本語のフォルダ名・ファイル名でも使える（Windows の W 版の関数を使い、std::filesystem::path で返す）
 *          ・選んでも、ゲームの作業フォルダは変わらない（変わると Assets などの読み込みが失敗するため。OFN_NOCHANGEDIR）
 *          ・サウンドが COM をマルチスレッドで初期化していて、この画面はシングルスレッドの COM でないと正しく動かないので、
 *            別のスレッドで出して、閉じるまで待つ
 *
 *          リプレイ以外（ステージの JSON を選ぶ など）でも使えるように、Core に置いている。
 */
#pragma once
#include <filesystem>
#include <optional>
#include <string>


namespace app
{
	namespace core
	{
		/**
		 * @brief 「ファイルを開く」画面に出す内容
		 */
		struct OpenFileRequest
		{
			/** 画面の題名 */
			std::wstring title = L"ファイルを開く";
			/** 種類の名前（例：L"リプレイ (*.json)"） */
			std::wstring filterName = L"すべてのファイル (*.*)";
			/** 出すファイルの形（例：L"*.json"） */
			std::wstring filterPattern = L"*.*";
			/** はじめに開くフォルダ（空なら Windows が決める） */
			std::filesystem::path initialFolder;
		};


		/**
		 * @brief 「ファイルを開く」画面を出す
		 * @return 選んだファイルの場所（キャンセルしたら空）
		 */
		std::optional<std::filesystem::path> ShowOpenFileDialog(const OpenFileRequest& request);

		/**
		 * @brief この PC のユーザーの「ドキュメント」フォルダ（例：C:/Users/名前/Documents）
		 * @details どこから・どのビルドで起動しても同じ場所になる。取れなければ空
		 */
		std::optional<std::filesystem::path> GetDocumentsFolder();

		/** フォルダをエクスプローラーで開く（ほかの人のファイルを入れるときなどに。ゲームは止まらない） */
		void OpenInExplorer(const std::filesystem::path& folder);
	}
}
