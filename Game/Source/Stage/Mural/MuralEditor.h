#pragma once


/**
 * @file MuralEditor.h
 * @brief 壁画（Mural）の見た目を調整する ImGui（デバッグウィンドウの「Murals」の中身）
 */
namespace app
{
	namespace stage
	{
		class MuralRenderer;
		struct MuralPlacement;
		struct MuralWallStyle;
		struct MuralChalkStyle;


		/**
		 * @brief 壁画の見た目を調整する ImGui
		 * @details ・MuralRenderer は ImGui を使わず、描くことだけをする。ImGui の項目はこのクラスにまとめる
		 *            （シーンに書くのは何もない。InGameEditor が Draw を1行呼ぶだけ）
		 *          ・ウィンドウは作らない（Begin / End はしない）。デバッグウィンドウの中で呼ぶ
		 *          ・壁画の位置・大きさ・絵は、ステージエディタ（F1）で1枚ずつ変える（ここは全部の壁画に共通の値）
		 */
		class MuralEditor
		{
		public:
			MuralEditor() = default;
			~MuralEditor() = default;

			/**
			 * @brief 調整項目を描く
			 * @param renderer 調整する壁画の描画
			 */
			void Draw(MuralRenderer& renderer);

		private:
			/** 置く奥行き */
			void DrawPlacement(MuralPlacement& placement);
			/** 残った壁（石） */
			void DrawWall(MuralWallStyle& wall);
			/** 白い線 */
			void DrawChalk(MuralChalkStyle& chalk);
		};
	}
}
