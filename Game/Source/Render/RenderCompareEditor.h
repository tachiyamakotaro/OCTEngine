#pragma once


/**
 * @file RenderCompareEditor.h
 * @brief 描画の機能を「あり／なし」で比べる ImGui（デバッグウィンドウの「Render Compare」の中身）
 * @details ポートフォリオ用の比較画像を撮るためのもの。ライティングの段階・影の方法・被写界深度を切り替え、
 *          画面を左右に分けて「左 = 比べる設定、右 = いつもの見た目」で並べて見られるようにする
 */
namespace app
{
	namespace render
	{
		/**
		 * @brief 描画を比べる ImGui
		 * @details ウィンドウは作らない（Begin / End はしない）。デバッグウィンドウの中で呼ぶ
		 */
		class RenderCompareEditor
		{
		public:
			RenderCompareEditor() = default;
			~RenderCompareEditor() = default;

			/**
			 * @brief 調整項目を描く
			 * @param renderingEngine 描画を比べる設定と被写界深度を持っているエンジン
			 * @param sceneLight 向きを変えるライト
			 */
			void Draw(RenderingEngine& renderingEngine, SceneLight& sceneLight);

		private:
			/** ライティングの段階 */
			void DrawLighting(RenderCompareSetting& compare);
			/** 影の方法・影を出す範囲 */
			void DrawShadow(RenderCompareSetting& compare);
			/** ライトの向き（影が見えやすい向きに変えるとき） */
			void DrawLightDirection(SceneLight& sceneLight);
			/** 被写界深度 */
			void DrawDof(RenderingEngine& renderingEngine);
			/** 画面を左右に分ける */
			void DrawSplit(RenderCompareSetting& compare);

			/** ライトの向きを変えているか */
			bool m_isOverrideLightDirection = false;
			/** 変えている間のライトの向き */
			Vector3 m_lightDirection = Vector3::Zero;
			/** 変える前のライトの向き（変えるのをやめたら戻す） */
			Vector3 m_savedLightDirection = Vector3::Zero;
		};
	}
}
