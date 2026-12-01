/**
 * @file MuralEditor.cpp
 * @brief 壁画（Mural）の見た目を調整する ImGui
 */
#include "stdafx.h"
#include "MuralEditor.h"

#include "MuralRenderer.h"
#include "imgui.h"


namespace app
{
	namespace stage
	{
		void MuralEditor::Draw(MuralRenderer& renderer)
		{
			// ほかの調整項目とラベルがかぶっても混ざらないようにする
			ImGui::PushID("MuralEditor");

			MuralParameter& param = renderer.GetParameterForEdit();
			ImGui::Checkbox("Visible", &param.isVisible);
			DrawPlacement(param.placement);
			DrawWall(param.wall);
			DrawChalk(param.chalk);

			ImGui::Separator();
			ImGui::Text("Murals: %d", static_cast<int>(renderer.GetCount()));
			const size_t missing = renderer.GetMissingTextureCount();
			if (missing > 0)
			{
				ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.4f, 1.0f), "Missing textures: %d (check the Texture path in F1)", static_cast<int>(missing));
			}
			ImGui::TextDisabled("Position / size / picture: select the mural in the Stage Editor (F1).");
			if (ImGui::Button("Reset Murals"))
			{
				renderer.ResetParameter();
			}
			ImGui::SetItemTooltip("Back to the values given in Init.");

			ImGui::PopID();
		}


		void MuralEditor::DrawPlacement(MuralPlacement& placement)
		{
			ImGui::SeparatorText("Placement");
			ImGui::PushID("Placement");
			ImGui::DragFloat("Z", &placement.z, 1.0f, 150.0f, 450.0f, "%.0f");
			ImGui::SetItemTooltip("Depth of the wall. Stage blocks end at 150, the near columns of the background are at 450.");
			ImGui::DragFloat("Thickness", &placement.thickness, 0.5f, 1.0f, 100.0f, "%.1f");
			ImGui::PopID();
		}


		void MuralEditor::DrawWall(MuralWallStyle& wall)
		{
			ImGui::SeparatorText("Wall");
			ImGui::PushID("Wall");
			ImGui::DragFloat("Stone Texture Size", &wall.stoneTextureWorldSize, 5.0f, 25.0f, 2000.0f, "%.0f");
			ImGui::SetItemTooltip("Same as Display > Stone Texture Size, so the stones line up with the stage blocks.");
			ImGui::SliderFloat("Brightness", &wall.brightness, 0.0f, 1.5f, "%.2f");
			ImGui::SetItemTooltip("Darker than the stage blocks so it looks like a far wall (not a floor you can stand on).");
			ImGui::SliderFloat("Edge Darkness", &wall.edgeDarkness, 0.0f, 1.0f, "%.2f");
			ImGui::SetItemTooltip("Darkness around the broken top edge and cracks.");
			ImGui::PopID();
		}


		void MuralEditor::DrawChalk(MuralChalkStyle& chalk)
		{
			ImGui::SeparatorText("Drawing");
			ImGui::PushID("Chalk");
			ImGui::ColorEdit3("Color", chalk.color);
			ImGui::SliderFloat("Opacity", &chalk.opacity, 0.0f, 1.0f, "%.2f");
			ImGui::SetItemTooltip("Smaller = the stone shows through (looks faintly drawn).");
			ImGui::SliderFloat("Glow", &chalk.glow, 0.0f, 2.0f, "%.2f");
			ImGui::SetItemTooltip("Self glow so the drawing is easy to see. Over 1 = bloom.");
			ImGui::PopID();
		}
	}
}
