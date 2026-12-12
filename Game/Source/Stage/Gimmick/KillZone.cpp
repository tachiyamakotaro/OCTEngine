/**
 * @file KillZone.cpp
 * @brief 死亡判定の範囲
 */
#include "stdafx.h"
#include "KillZone.h"
#include "GimmickEditTools.h"


namespace app
{
	namespace stage
	{
		namespace
		{
			const ImU32 EDITOR_COLOR_KILL = IM_COL32(255, 70, 60, 255);
			const ImU32 EDITOR_COLOR_FILL = IM_COL32(140, 20, 20, 110);
		}


		KillZone::KillZone(const char* name, const float x, const float y, const float width, const float height)
			: RectGimmick(name, x, y, width, height)
		{}


		void KillZone::DrawEditor(const EditorCanvas& canvas, const bool isSelected) const
		{
			// 赤い範囲（ゲーム中は見えない）
			canvas.Rect(rect, EDITOR_COLOR_FILL, EditorCanvas::Pick(isSelected, EDITOR_COLOR_KILL));
			canvas.Label({ rect.min.x, rect.max.y }, name);
		}


		void KillZone::DrawInspector(GimmickInspector& inspector)
		{
			RectGimmick::DrawInspector(inspector);
			ImGui::TextWrapped("The player dies as soon as the body touches this area. Invisible in game, no collision.");
			ImGui::TextWrapped("Put it inside a pit, a little below the floor so a jump over the pit does not touch it.");
		}
	}
}
