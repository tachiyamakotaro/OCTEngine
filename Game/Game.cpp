/**
 * @file Game.cpp
 * @brief ゲーム本体（シーンの管理を動かすだけ）
 */
#include "stdafx.h"
#include "Game.h"
#include "imgui.h"
#include "Source/Core/Fade.h"
#include "Source/PlayLog/PlayLog.h"
#include "Source/Replay/ReplaySystem.h"
#include "Source/Scene/SceneManager.h"
#include "Source/Sound/SoundManager.h"



Game::Game()
{}


Game::~Game()
{
	// シーン（とその画像）を先に消してから、フェードを消す
	app::SceneManager::DestroyInstance();
	app::core::Fade::Delete();
	app::SoundManager::DestroyInstance();
	// プレイログ（インゲーム中にゲームを終えたときは、ここでファイルを作る）
	app::playlog::PlayLog::Get().FinishPlay();
	app::playlog::PlayLog::DestroyInstance();
	app::replay::ReplaySystem::DestroyInstance();
}


bool Game::Start()
{
	// サウンド → フェード → シーンの管理 の順に作る（最初のシーン＝タイトルもここで作られる）
	app::SoundManager::CreateInstance();
	app::core::Fade::Create();
	// プレイログ（シーンより先に作る。シーンの管理とインゲームのシーンが使うため）
	app::playlog::PlayLog::CreateInstance();
	// リプレイ（シーンより先に作る。インゲームのシーンが使うため）
	app::replay::ReplaySystem::CreateInstance();
	app::SceneManager::CreateInstance();
	return true;
}


void Game::Update()
{
	// F4：デバッグ用の表示と操作（ImGui・F1/F2/F5）を ON / OFF する。Debug・Release のどちらでも効く。文字入力中は無視する
	if (app::debug::IsDebugUIAvailable() && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F4, false))
	{
		app::debug::SetDebugUIVisible(!app::debug::IsDebugUIVisible());
	}

	app::SceneManager::GetInstance()->Update();
	// シーンがリクエストした SE をまとめて鳴らす
	app::SoundManager::Get().Update();
}


void Game::Render(RenderContext& rc)
{
	app::SceneManager::GetInstance()->Render(rc);
}
