/**
 * @file RenderCompareEditor.cpp
 * @brief 描画の機能を「あり／なし」で比べる ImGui
 */
#include "stdafx.h"
#include "RenderCompareEditor.h"

#include "imgui.h"


namespace app
{
	namespace render
	{
		namespace
		{
			/** LightingStep の並びと同じ */
			constexpr const char* LIGHTING_STEP_NAMES[] =
			{
				"Full (normal)",
				"Albedo only (no light)",
				"+ Ambient",
				"+ Diffuse",
				"+ Specular (with specular map)",
				"+ Normal map (no point light)",
			};
			static_assert(sizeof(LIGHTING_STEP_NAMES) / sizeof(LIGHTING_STEP_NAMES[0]) == static_cast<size_t>(LightingStep::Num),
				"LIGHTING_STEP_NAMES の数が LightingStep と合わない");

			/** ShadowMode の並びと同じ */
			constexpr const char* SHADOW_MODE_NAMES[] =
			{
				"VSM (normal)",
				"None",
				"Hard (1 sample)",
				"PCF (3x3 samples)",
			};
			static_assert(sizeof(SHADOW_MODE_NAMES) / sizeof(SHADOW_MODE_NAMES[0]) == static_cast<size_t>(ShadowMode::Num),
				"SHADOW_MODE_NAMES の数が ShadowMode と合わない");

			/** ライトの向きがこれより短いときは、向きが決まらないので変えない */
			constexpr float MIN_DIRECTION_LENGTH_SQ = 0.0001f;
		}


		void RenderCompareEditor::Draw(RenderingEngine& renderingEngine, SceneLight& sceneLight)
		{
			// ほかの調整項目とラベルがかぶっても混ざらないようにする
			ImGui::PushID("RenderCompareEditor");

			RenderCompareSetting& compare = renderingEngine.GetRenderCompare();
			DrawLighting(compare);
			ImGui::Separator();
			DrawShadow(compare);
			DrawLightDirection(sceneLight);
			ImGui::Separator();
			DrawDof(renderingEngine);
			ImGui::Separator();
			DrawSplit(compare);

			ImGui::PopID();
		}


		void RenderCompareEditor::DrawLighting(RenderCompareSetting& compare)
		{
			int lightingStep = static_cast<int>(compare.lightingStep);
			if (ImGui::Combo("Lighting", &lightingStep, LIGHTING_STEP_NAMES, static_cast<int>(LightingStep::Num)))
			{
				compare.lightingStep = static_cast<LightingStep>(lightingStep);
			}
			ImGui::SetItemTooltip("How much of the lighting is calculated (model.fx).");
		}


		void RenderCompareEditor::DrawShadow(RenderCompareSetting& compare)
		{
			int shadowMode = static_cast<int>(compare.shadowMode);
			if (ImGui::Combo("Shadow", &shadowMode, SHADOW_MODE_NAMES, static_cast<int>(ShadowMode::Num)))
			{
				compare.shadowMode = static_cast<ShadowMode>(shadowMode);
			}
			ImGui::Checkbox("Shadow Around Camera", &compare.isShadowFollowCamera);
			ImGui::SetItemTooltip("Off: shadows only near the world origin (normal). On: shadows around the camera.");
		}


		void RenderCompareEditor::DrawLightDirection(SceneLight& sceneLight)
		{
			if (ImGui::Checkbox("Override Light Direction", &m_isOverrideLightDirection))
			{
				if (m_isOverrideLightDirection)
				{
					// 変える前の向きを覚えておき、そこから動かす
					m_savedLightDirection = sceneLight.GetSceneLight().direction;
					m_lightDirection = m_savedLightDirection;
				}
				else
				{
					sceneLight.SetDirection(m_savedLightDirection);
				}
			}
			ImGui::SetItemTooltip("Change the light direction to make shadows easy to see. Uncheck to restore.");

			if (!m_isOverrideLightDirection)
			{
				return;
			}

			ImGui::DragFloat3("Light Direction", &m_lightDirection.x, 0.01f, -1.0f, 1.0f, "%.2f");
			if (m_lightDirection.LengthSq() < MIN_DIRECTION_LENGTH_SQ)
			{
				return;
			}
			Vector3 direction = m_lightDirection;
			direction.Normalize();
			sceneLight.SetDirection(direction);
		}


		void RenderCompareEditor::DrawDof(RenderingEngine& renderingEngine)
		{
			ImGui::Checkbox("Enable DOF", &renderingEngine.IsEnableDof());
			ImGui::DragFloat("Focus Distance", &renderingEngine.GetFocusDistance(), 5.0f, 0.0f, 10000.0f, "%.0f");
			ImGui::SetItemTooltip("Distance from the camera that is in focus.");
			ImGui::DragFloat("Focus Range", &renderingEngine.GetFocusRange(), 5.0f, 1.0f, 10000.0f, "%.0f");
			ImGui::SetItemTooltip("Outside this range is fully blurred.");
		}


		void RenderCompareEditor::DrawSplit(RenderCompareSetting& compare)
		{
			ImGui::Checkbox("Split Screen", &compare.isSplit);
			ImGui::SetItemTooltip("Left of the line = settings above, right = normal look.");
			if (!compare.isSplit)
			{
				return;
			}

			ImGui::SliderFloat("Split Position", &compare.splitRate, 0.0f, 1.0f, "%.2f");
			ImGui::TextUnformatted("Turn off on the left side:");
			ImGui::Checkbox("Outline", &compare.leftSideOff.outline);
			ImGui::SameLine();
			ImGui::Checkbox("Bloom", &compare.leftSideOff.bloom);
			ImGui::SameLine();
			ImGui::Checkbox("DOF", &compare.leftSideOff.dof);
		}
	}
}
