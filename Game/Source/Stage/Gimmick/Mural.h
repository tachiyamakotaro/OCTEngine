/**
 * @file Mural.h
 * @brief 壁画（ステージの奥に崩れずに残った遺跡の壁と、そこに描かれた操作のヒントの絵。見た目だけ）
 */
#pragma once
#include "RectGimmick.h"
#include <string>


namespace app
{
	namespace stage
	{
		/**
		 * @brief 壁画
		 * @details ・ステージの奥（地形より奥、背景の回廊より手前）に、崩れ落ちずに残った石の壁を立て、
		 *            そこに白い線で描いた絵（文字はない）を見せる。初めてその操作を使う場面に置いてヒントにする。
		 *            石は地形と同じ rock.DDS。壁の形（崩れた上の端）と絵は texture の画像（DDS）が決める。
		 *          ・当たり判定・光・信号には何も関係しない（見た目だけ）。
		 *          ・rect が壁の大きさ（左下とサイズ）。画像は rect いっぱいに貼られるので、画像の縦横の比に合わせる
		 *            （今の壁画は 1024×800 なので、幅：高さ = 1.28：1。例：600×470）。
		 *          ・描くのは MuralRenderer（Source/Stage/Mural）。奥行きや明るさは MuralParameter で全部の壁画に共通。
		 */
		class Mural : public RectGimmick
		{
		public:
			/** 新しく置いたときの絵 */
			static constexpr const char* DEFAULT_TEXTURE = "Assets/sprite/mural/mural_dash.dds";

			/** 絵の画像（DDS。Game フォルダからのパス） */
			std::string texture = DEFAULT_TEXTURE;


		public:
			const char* GetTypeName() const override { return "Mural"; }
			std::unique_ptr<GimmickBase> Clone() const override { return std::make_unique<Mural>(*this); }

			/** 見取り図では地形と同じく奥に描く（上に置いたギミックを選びやすいように） */
			EditorLayer GetEditorLayer() const override { return EditorLayer::Back; }
			void DrawEditor(const EditorCanvas& canvas, bool isSelected) const override;
			void DrawInspector(GimmickInspector& inspector) override;
			void Serialize(GimmickArchive& archive) override;


		public:
			/** x, y は左下。texturePath は絵の画像（nullptr なら DEFAULT_TEXTURE） */
			Mural(const char* name, float x, float y, float width, float height, const char* texturePath);
		};
	}
}
