/**
 * @file Mural.cpp
 * @brief 壁画
 */
#include "stdafx.h"
#include "Mural.h"
#include "GimmickArchive.h"
#include "GimmickEditTools.h"
#include <cstdio>


namespace app
{
	namespace stage
	{
		namespace
		{
			const ImU32 EDITOR_COLOR_LINE = IM_COL32(215, 180, 110, 255);
			const ImU32 EDITOR_COLOR_FILL = IM_COL32(120, 95, 50, 70);

			/**
			 * @brief インスペクターの「Preset」ボタンで選べる絵
			 * @details 新しい壁画の画像を作ったら、ここに1行足す（Tools/gen_mural_textures.py の MURALS と同じ名前）
			 */
			struct MuralPreset
			{
				const char* label;
				const char* texture;
			};
			constexpr MuralPreset MURAL_PRESETS[] = {
				{ "Dash", "Assets/sprite/mural/mural_dash.dds" },
				{ "Wall Jump", "Assets/sprite/mural/mural_walljump.dds" },
			};
			/** 画像の縦横の比（幅 ÷ 高さ。今の壁画は 1024×800） */
			constexpr float MURAL_IMAGE_ASPECT = 1024.0f / 800.0f;
		}


		Mural::Mural(const char* name, const float x, const float y, const float width, const float height, const char* texturePath)
			: RectGimmick(name, x, y, width, height)
			, texture(texturePath != nullptr ? texturePath : DEFAULT_TEXTURE)
		{}


		void Mural::DrawEditor(const EditorCanvas& canvas, const bool isSelected) const
		{
			// 壁の枠と、絵があることがわかるように斜めの線を1本
			const ImU32 color = EditorCanvas::Pick(isSelected, EDITOR_COLOR_LINE);
			canvas.Rect(rect, EDITOR_COLOR_FILL, color);
			canvas.Line({ rect.min.x, rect.max.y }, { rect.max.x, rect.min.y }, color);
			canvas.Label({ rect.min.x, rect.max.y }, name + " (mural)");
		}


		void Mural::DrawInspector(GimmickInspector& inspector)
		{
			RectGimmick::DrawInspector(inspector);

			char buffer[160];
			std::snprintf(buffer, sizeof(buffer), "%s", texture.c_str());
			if (ImGui::InputText("Texture", buffer, sizeof(buffer)))
			{
				texture = buffer;
			}
			ImGui::SetItemTooltip("DDS image of the mural (path from the Game folder).");

			ImGui::TextUnformatted("Preset:");
			for (const MuralPreset& preset : MURAL_PRESETS)
			{
				ImGui::SameLine();
				if (ImGui::SmallButton(preset.label))
				{
					texture = preset.texture;
				}
			}

			// 画像が伸びないように、高さを今の幅に合わせる（左下はそのまま）
			if (ImGui::SmallButton("Fit Height To Image"))
			{
				rect.max.y = rect.min.y + rect.Width() / MURAL_IMAGE_ASPECT;
			}
			ImGui::SetItemTooltip("Keep the width and change the height so the image is not stretched.");
			ImGui::TextDisabled("Only a picture. No collision, no light.");
		}


		void Mural::Serialize(GimmickArchive& archive)
		{
			RectGimmick::Serialize(archive);
			archive.Field("texture", texture);
		}
	}
}
