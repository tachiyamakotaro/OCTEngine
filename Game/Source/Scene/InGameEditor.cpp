/**
 * @file InGameEditor.cpp
 * @brief インゲームのデバッグウィンドウ「Game (F2)」
 */
#include "stdafx.h"
#include "InGameEditor.h"

#include "imgui.h"
#include "Source/Actor/Character/Player/Player.h"
#include "Source/Camera/EventCamera.h"
#include "Source/Camera/GameCamera.h"
#include "Source/Core/IrisWipe.h"
#include "Source/Effect/GameplayEffectPlayer.h"
#include "Source/Render/DarknessRenderer.h"
#include "Source/Sound/GameplaySEPlayer.h"
#include "Source/Stage/Editor/StageDebugOverlay.h"
#include "Source/Stage/GimmickMarkRenderer.h"
#include "Source/Stage/GimmickRenderer.h"
#include "Source/Stage/Goal/ClearSequence.h"
#include "Source/Stage/Goal/GoalGateRenderer.h"
#include "Source/Stage/Mirror/MirrorOutlineRenderer.h"
#include "Source/Stage/Mural/MuralRenderer.h"
#include "Source/Stage/Stage.h"
#include "Source/Stage/StageCatalog.h"
#include "Source/Stage/StageRenderer.h"
#include "Source/Timer/StageTimer.h"
#include "Source/UI/MirrorPromptUI.h"
#include "Source/UI/TimerUI.h"


namespace
{
	/** ウィンドウを最初に出す位置と幅 */
	const ImVec2 WINDOW_POSITION(20.0f, 20.0f);
	const ImVec2 WINDOW_SIZE(340.0f, 0.0f);
	/** 読み込みのメッセージの色 */
	const ImVec4 MESSAGE_COLOR(1.0f, 0.5f, 0.4f, 1.0f);
}


namespace app
{
	void InGameEditor::Init(const InGameEditTargets& targets)
	{
		m_targets = targets;
	}


	InGameEditorRequest InGameEditor::Draw(const InGameStatus& status)
	{
		// リプレイの再生中の表示は、ウィンドウを閉じていても出す
		m_replayEditor.DrawOverlay();

		if (!m_isOpen || !IsReady())
		{
			return InGameEditorRequest();
		}

		ImGui::SetNextWindowPos(WINDOW_POSITION, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize(WINDOW_SIZE, ImGuiCond_FirstUseEver);
		if (!ImGui::Begin("Game (F2)", &m_isOpen))
		{
			ImGui::End();
			return InGameEditorRequest();
		}

		DrawHelp();
		const bool isRestart = DrawPlayer();
		InGameEditorRequest request = DrawStage(status);
		request.isRestart = request.isRestart || isRestart;
		// リプレイ（ボタンは ReplaySystem に命じるだけ。シーンの作り直しは DebugScene::RequestScene がする）
		if (ImGui::CollapsingHeader("Replay", ImGuiTreeNodeFlags_DefaultOpen))
		{
			m_replayEditor.Draw();
		}
		DrawFeatureEditors();
		DrawDisplay();

		ImGui::End();
		return request;
	}


	void InGameEditor::DrawHelp()
	{
		ImGui::TextUnformatted("F1: Stage Editor   F2: This window   F3: Whole Stage View   F5: Restart");
		ImGui::TextUnformatted("Mouse: drag the player (screen edge = scroll) / Ctrl+Click: warp there");
	}


	bool InGameEditor::DrawPlayer()
	{
		ImGui::SeparatorText("Player");
		m_playerEditor.DrawStatus(*m_targets.player);

		const bool isRestart = ImGui::Button("Restart (F5)");
		ImGui::SetItemTooltip("Keep the stage layout. Reset players, doors, lights and ice. Respawn at the last checkpoint.");
		return isRestart;
	}


	InGameEditorRequest InGameEditor::DrawStage(const InGameStatus& status)
	{
		InGameEditorRequest request;

		ImGui::SeparatorText("Stage");
		const int currentStage = stage::GetCurrentStageIndex();
		ImGui::Text("%s  (%d / %d)", stage::STAGE_INFO_TABLE[currentStage].name, currentStage + 1, stage::STAGE_COUNT);
		// ステージの切り替え（StageCatalog.h の表から選ぶ）
		if (ImGui::BeginCombo("Stage", stage::STAGE_INFO_TABLE[currentStage].name))
		{
			for (int i = 0; i < stage::STAGE_COUNT; ++i)
			{
				if (ImGui::Selectable(stage::STAGE_INFO_TABLE[i].name, i == currentStage) && i != currentStage)
				{
					request.changeStageIndex = i;
				}
			}
			ImGui::EndCombo();
		}
		ImGui::SetItemTooltip("Load another stage from its JSON files. Unsaved editor changes are lost.");

		// ゴールに触れたのと同じ扱いにする（次のステージへ進む流れ・ゲームクリアの確認用）
		ImGui::BeginDisabled(status.isCleared);
		request.isClearStage = ImGui::Button("Clear This Stage");
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("Same as touching the goal: next stage, or the result screen after the last stage.");

		// ステージ開始の演出をもう一度見る（今の場所で。丸が開く・カメラが引く速さの調整用）
		ImGui::BeginDisabled(status.isCleared);
		request.isReplayStart = ImGui::Button("Replay Start");
		ImGui::EndDisabled();
		ImGui::SetItemTooltip("Play the stage start again (small circle + zoom in -> open + zoom out) at the current position.");

		request.isReloadStage = ImGui::Button("Reload JSON");
		ImGui::SetItemTooltip("Rebuild the stage from the JSON files (%s). Unsaved editor changes are lost.", stage::GetCurrentStageInfo().name);

		// 読み込みのメッセージ（失敗の理由・飛ばしたギミック）
		if (status.stageMessages != nullptr)
		{
			for (const std::string& message : *status.stageMessages)
			{
				ImGui::TextColored(MESSAGE_COLOR, "%s", message.c_str());
			}
		}
		ImGui::Checkbox("Auto restart on death", &m_isAutoRestart);
		ImGui::Text("Respawn: %s (%.0f, %.0f)", status.respawn.name.empty() ? "Start" : status.respawn.name.c_str(),
			status.respawn.position.x, status.respawn.position.y);
		ImGui::Text("Warps: %d   %s", status.warpCount, status.isCleared ? "CLEARED!" : "");

		// チェックポイントへワープ（部屋2などを最初から確かめたいとき）
		const std::optional<RespawnPoint> warpTo = DrawWarpButtons(status);
		if (warpTo.has_value())
		{
			request.isWarp = true;
			request.warpTo = warpTo.value();
		}
		return request;
	}


	std::optional<RespawnPoint> InGameEditor::DrawWarpButtons(const InGameStatus& status)
	{
		const auto checkpoints = m_targets.stage->GetGimmicks().View<stage::Checkpoint>();
		if (checkpoints.empty())
		{
			return std::nullopt;
		}

		std::optional<RespawnPoint> warpTo;
		ImGui::TextUnformatted("Warp:");
		if (ImGui::SmallButton("Start"))
		{
			// 名前が空 = ステージの開始位置
			warpTo = RespawnPoint{ std::string(), status.startPosition };
		}
		for (const stage::Checkpoint& checkpoint : checkpoints)
		{
			ImGui::SameLine();
			ImGui::PushID(&checkpoint);
			if (ImGui::SmallButton(checkpoint.name.empty() ? "(no name)" : checkpoint.name.c_str()))
			{
				warpTo = RespawnPoint{ checkpoint.name, checkpoint.GetSpawnPosition() };
			}
			ImGui::PopID();
		}
		return warpTo;
	}


	void InGameEditor::DrawFeatureEditors()
	{
		// ---- 時間制限（中身はタイマーと表示のクラスが作る） ----
		if (ImGui::CollapsingHeader("Timer", ImGuiTreeNodeFlags_DefaultOpen))
		{
			m_targets.stageTimer->DrawSettingsUI();
			m_targets.timerUI->DrawSettingsUI();
		}
		// ---- 反射鏡のインタラクト表示 ----
		if (ImGui::CollapsingHeader("Mirror Prompt"))
		{
			m_targets.mirrorPromptUI->DrawSettingsUI();
		}
		// ---- ギミックの印（電球マーク・歯車・レール） ----
		if (ImGui::CollapsingHeader("Gimmick Marks"))
		{
			m_gimmickMarkEditor.Draw(*m_targets.gimmickMarkRenderer);
		}
		// ---- 反射鏡の見え方（面を手前に向ける傾き・縁取り） ----
		if (ImGui::CollapsingHeader("Mirror Look") && m_targets.mirrorOutlineRenderer != nullptr)
		{
			m_mirrorLookEditor.Draw(m_targets.gimmickRenderer->GetConfig().lightMirror, *m_targets.mirrorOutlineRenderer);
		}
		// ---- ゴールの門とクリアの演出（扉が開く・丸く閉じるフェード） ----
		if (ImGui::CollapsingHeader("Goal"))
		{
			m_goalEditor.Draw(*m_targets.clearSequence, *m_targets.goalGateRenderer, *m_targets.irisWipe);
		}
		// ---- ステージ開始の演出（小さい丸 → 丸が開く） ----
		if (ImGui::CollapsingHeader("Stage Start"))
		{
			m_startEditor.Draw(*m_targets.startSequence);
		}
		// ---- ステージの奥の背景（回廊・松明・ステージの外の色） ----
		if (ImGui::CollapsingHeader("Background"))
		{
			m_backgroundEditor.Draw(*m_targets.backgroundRenderer);
		}
		// ---- 壁画（奥に残った壁と操作の絵。位置と絵はステージエディタで1枚ずつ） ----
		if (ImGui::CollapsingHeader("Murals"))
		{
			m_muralEditor.Draw(*m_targets.muralRenderer);
		}
		// ---- 動きの調整 ----
		if (ImGui::CollapsingHeader("Tuning"))
		{
			m_playerEditor.DrawTuning(m_targets.player->GetPlayerParameterForEdit());
		}
		// ---- アウトライン（黒い縁） ----
		if (ImGui::CollapsingHeader("Outline"))
		{
			m_outlineEditor.Draw(*RenderingEngine::GetInstance());
		}
		// ---- ブルーム（明るい所から光があふれる効果） ----
		if (ImGui::CollapsingHeader("Bloom"))
		{
			m_bloomEditor.Draw(*RenderingEngine::GetInstance());
		}
		// ---- 描画の比較（ライティングの段階・影の方法・被写界深度、画面を左右に分けて比べる） ----
		if (ImGui::CollapsingHeader("Render Compare"))
		{
			m_renderCompareEditor.Draw(*RenderingEngine::GetInstance(), *SceneLight::GetInstance());
		}
		// ---- カメラ ----
		if (ImGui::CollapsingHeader("Camera"))
		{
			m_cameraEditor.Draw(*m_targets.camera);
		}
		// ---- 特定の場面でだけ寄るカメラ ----
		if (ImGui::CollapsingHeader("Event Camera"))
		{
			m_eventCameraEditor.Draw(*m_targets.eventCamera);
		}
		// ---- SE ----
		if (ImGui::CollapsingHeader("Sound"))
		{
			m_seEditor.Draw(*m_targets.sePlayer);
		}
		// ---- エフェクト（プレイヤーの動きの土ぼこり） ----
		if (ImGui::CollapsingHeader("Effect"))
		{
			m_effectEditor.Draw(*m_targets.effectPlayer);
		}
	}


	void InGameEditor::DrawDisplay()
	{
		if (!ImGui::CollapsingHeader("Display", ImGuiTreeNodeFlags_DefaultOpen))
		{
			return;
		}
		m_targets.overlay->DrawSettingsUI();
		if (ImGui::TreeNode("Darkness"))
		{
			m_darknessEditor.Draw(*m_targets.darknessRenderer);
			ImGui::Checkbox("Show All Hidden Floors", &m_targets.gimmickRenderer->GetConfig().isShowAllHiddenFloors);
			ImGui::SetItemTooltip("Draw every Hidden Floor even when it is not lit (for screenshots).\nWhether the player can stand on it does not change.");
			ImGui::TreePop();
		}
		DrawStageView();
	}


	void InGameEditor::DrawStageView()
	{
		stage::StageRenderer::Config& stageConfig = m_targets.stageRenderer->GetConfig();
		ImGui::DragFloat("Floor Depth", &stageConfig.depth, 5.0f, 10.0f, 5000.0f, "%.0f");
		ImGui::DragFloat("Stone Texture Size", &stageConfig.stoneTextureWorldSize, 5.0f, 25.0f, 2000.0f, "%.0f");
		ImGui::SetItemTooltip("World length of one rock.DDS tile on the stage blocks. Smaller = smaller stones.");
		if (ImGui::TreeNode("Solar Color"))
		{
			// 動く床・動く壁の色。電気がたまるにつれて Empty → Full に変わる（本体とパネルで別の色）
			ImGui::ColorEdit3("Body Empty", stageConfig.bodyEmptyColor.rgb);
			ImGui::ColorEdit3("Body Full", stageConfig.bodyFullColor.rgb);
			ImGui::ColorEdit3("Panel Empty", stageConfig.panelEmptyColor.rgb);
			ImGui::ColorEdit3("Panel Full", stageConfig.panelFullColor.rgb);
			ImGui::SliderFloat("Panel Full Glow", &stageConfig.panelFullColor.glow, 0.0f, 3.0f, "%.2f");
			ImGui::SetItemTooltip("Self glow of the panel cells when full. Over 1 = bloom.");
			ImGui::TreePop();
		}
	}


	bool InGameEditor::IsReady() const
	{
		const InGameEditTargets& t = m_targets;
		return t.player != nullptr && t.stage != nullptr && t.stageTimer != nullptr && t.timerUI != nullptr
			&& t.mirrorPromptUI != nullptr && t.camera != nullptr && t.eventCamera != nullptr && t.sePlayer != nullptr && t.effectPlayer != nullptr && t.overlay != nullptr
			&& t.darknessRenderer != nullptr && t.stageRenderer != nullptr && t.backgroundRenderer != nullptr
			&& t.gimmickRenderer != nullptr
			&& t.gimmickMarkRenderer != nullptr && t.muralRenderer != nullptr
			&& t.clearSequence != nullptr && t.startSequence != nullptr && t.goalGateRenderer != nullptr && t.irisWipe != nullptr;
	}
}
