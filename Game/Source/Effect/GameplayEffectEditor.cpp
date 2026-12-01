/**
 * @file GameplayEffectEditor.cpp
 * @brief インゲームのエフェクト（GameplayEffectPlayer）を調整する ImGui
 */
#include "stdafx.h"
#include "GameplayEffectEditor.h"

#include "GameplayEffectPlayer.h"
#include "imgui.h"


namespace app
{
	namespace effect
	{
		void GameplayEffectEditor::Draw(GameplayEffectPlayer& effectPlayer)
		{
			// ほかの調整項目とラベルがかぶっても混ざらないようにする
			ImGui::PushID("GameplayEffectEditor");
			ImGui::Checkbox("Gameplay Effect", &effectPlayer.isEnabled);
			DrawDust(effectPlayer);
			ImGui::Separator();
			DrawMotion(effectPlayer);
			ImGui::Text("Puffs: %d", effectPlayer.GetPuffCount());
			ImGui::PopID();
		}


		void GameplayEffectEditor::DrawDust(GameplayEffectPlayer& effectPlayer)
		{
			ImGui::DragFloat("Dash Dust Scale", &effectPlayer.dashDustScale, 0.1f, 0.0f, 50.0f, "%.1f");
			ImGui::SetItemTooltip("Size of the dust when the dash starts. 0 = off.\n(Smoke size 1 is about 10 wide)");
			ImGui::DragFloat("Dash Trail Dust Scale", &effectPlayer.dashTrailDustScale, 0.1f, 0.0f, 50.0f, "%.1f");
			ImGui::SetItemTooltip("Size of the small dust puffs while dashing. 0 = off.");
			ImGui::DragFloat("Dash Trail Dust Interval", &effectPlayer.dashTrailDustInterval, 0.01f, 0.02f, 1.0f, "%.2f s");
			ImGui::SetItemTooltip("Time between the small dust puffs while dashing.");
			ImGui::DragFloat("Wall Kick Dust Scale", &effectPlayer.wallKickDustScale, 0.1f, 0.0f, 50.0f, "%.1f");
			ImGui::SetItemTooltip("Size of the dust when wall jumping. 0 = off.");
			ImGui::DragFloat("Wall Kick Dust Height", &effectPlayer.wallKickDustHeight, 1.0f, 0.0f, 200.0f, "%.0f");
			ImGui::SetItemTooltip("Height of the wall kick dust from the feet.");
		}


		void GameplayEffectEditor::DrawMotion(GameplayEffectPlayer& effectPlayer)
		{
			ImGui::DragFloat("Dust Spread Speed", &effectPlayer.dustSpreadSpeed, 1.0f, 0.0f, 1000.0f, "%.0f");
			ImGui::SetItemTooltip("How fast each puff moves outward from where it was made.\nDistance is about Speed / Slow Down.");
			ImGui::DragFloat("Dust Rise Speed", &effectPlayer.dustRiseSpeed, 1.0f, 0.0f, 1000.0f, "%.0f");
			ImGui::SetItemTooltip("How fast each puff rises.");
			ImGui::DragFloat("Dust Slow Down", &effectPlayer.dustSlowDown, 0.05f, 0.1f, 20.0f, "%.2f");
			ImGui::SetItemTooltip("How quickly the puffs stop moving. Larger = stops sooner.");
			ImGui::DragFloat("Dust Grow Scale", &effectPlayer.dustGrowScaleRate, 0.01f, 0.1f, 5.0f, "x%.2f");
			ImGui::SetItemTooltip("Final size of each puff (times the starting size).");
			ImGui::DragFloat("Dust Grow Time", &effectPlayer.dustGrowTime, 0.01f, 0.0f, 3.0f, "%.2f s");
			ImGui::SetItemTooltip("Time to grow to the final size.");
		}
	}
}
