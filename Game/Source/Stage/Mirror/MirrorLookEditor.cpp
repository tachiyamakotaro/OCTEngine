/**
 * @file MirrorLookEditor.cpp
 * @brief 反射鏡の見え方（鏡の面を手前に向ける傾き・縁取り）を調整する ImGui
 */
#include "stdafx.h"
#include "MirrorLookEditor.h"

#include "Source/Stage/Mirror/MirrorOutlineRenderer.h"
#include "Source/Stage/Mirror/MirrorShape.h"
#include "imgui.h"


namespace app
{
	namespace stage
	{
		void MirrorLookEditor::Draw(MirrorShape& shape, MirrorOutlineRenderer& outline)
		{
			// ほかの調整項目とラベルがかぶっても混ざらないようにする
			ImGui::PushID("MirrorLookEditor");
			DrawShape(shape);
			DrawOutline(outline);
			ImGui::PopID();
		}


		void MirrorLookEditor::DrawShape(MirrorShape& shape)
		{
			ImGui::SeparatorText("Mirror Face");
			ImGui::PushID("Shape");
			ImGui::SliderFloat("Tilt (Face Up)", &shape.faceTiltUpDeg, 0.0f, 60.0f, "%.0f deg");
			ImGui::SetItemTooltip("Turns the mirror face toward the camera when the face points up.\nThe camera looks down, so a small value is enough. 0 = old look.");
			ImGui::SliderFloat("Tilt (Face Down)", &shape.faceTiltDownDeg, 0.0f, 60.0f, "%.0f deg");
			ImGui::SetItemTooltip("Turns the mirror face toward the camera when the face points down.\nSideways mirrors use the middle of the two. Visual only (the light still reflects on the line).");
			ImGui::DragFloat("Thickness", &shape.thickness, 0.5f, 1.0f, 60.0f, "%.1f");
			ImGui::SetItemTooltip("Visual only. The light still hits a line.");
			ImGui::DragFloat("Depth", &shape.depth, 1.0f, 1.0f, 300.0f, "%.0f");
			ImGui::SetItemTooltip("If you change this, also change Gimmick Marks > Placement > Mirror Depth (the gear sits in front of the mirror).");
			if (ImGui::Button("Reset Shape"))
			{
				shape = MirrorShape();
			}
			ImGui::PopID();
		}


		void MirrorLookEditor::DrawOutline(MirrorOutlineRenderer& renderer)
		{
			ImGui::SeparatorText("Mirror Outline");
			ImGui::PushID("Outline");
			MirrorOutlineParameter& param = renderer.GetParameterForEdit();
			ImGui::Checkbox("Visible", &param.isVisible);
			ImGui::ColorEdit3("Color", param.color);
			ImGui::SliderFloat("Brightness", &param.brightness, 0.0f, 5.0f, "%.2f");
			ImGui::SetItemTooltip("Over 1 = bloom.");
			ImGui::SliderFloat("Opacity", &param.opacity, 0.0f, 1.0f, "%.2f");
			ImGui::SliderFloat("Width", &param.widthPx, 0.5f, 8.0f, "%.1f px");
			ImGui::SetItemTooltip("Screen pixels. Same width when the camera zooms.");
			DrawTarget(param.target);

			ImGui::Text("Outlined Mirrors: %d", static_cast<int>(renderer.GetCount()));
			if (ImGui::Button("Reset Outline"))
			{
				renderer.ResetParameter();
			}
			ImGui::SetItemTooltip("Back to the values given in Init.");
			ImGui::PopID();
		}


		void MirrorLookEditor::DrawTarget(MirrorOutlineTarget& target)
		{
			ImGui::TextUnformatted("Target");
			ImGui::Checkbox("Rotatable", &target.isRotatable);
			ImGui::SameLine();
			ImGui::Checkbox("Movable", &target.isMovable);
			ImGui::SameLine();
			ImGui::Checkbox("Fixed", &target.isFixed);
			ImGui::SetItemTooltip("Mirrors that can neither rotate nor move.");
		}
	}
}
