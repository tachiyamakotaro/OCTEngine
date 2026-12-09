#pragma once


/**
 * @file MirrorLookEditor.h
 * @brief 反射鏡の見え方（鏡の面を手前に向ける傾き・縁取り）を調整する ImGui（デバッグウィンドウの「Mirror Look」の中身）
 */
namespace app
{
	namespace stage
	{
		struct MirrorShape;
		struct MirrorOutlineTarget;
		class MirrorOutlineRenderer;


		/**
		 * @brief 反射鏡の見え方を調整する ImGui
		 * @details ・MirrorShape（GimmickRenderer が持つ鏡の形）と MirrorOutlineRenderer は ImGui を使わない。項目はこのクラスにまとめる
		 *          ・ウィンドウは作らない（Begin / End はしない）。デバッグウィンドウの中で呼ぶ
		 */
		class MirrorLookEditor
		{
		public:
			MirrorLookEditor() = default;
			~MirrorLookEditor() = default;

			/**
			 * @brief 調整項目を描く
			 * @param shape 鏡のモデルの形と傾き（GimmickRenderer の Config の lightMirror）
			 * @param outline 鏡の縁取り
			 */
			void Draw(MirrorShape& shape, MirrorOutlineRenderer& outline);

		private:
			/** 鏡の形と、面を手前に向ける傾き */
			void DrawShape(MirrorShape& shape);
			/** 縁取り */
			void DrawOutline(MirrorOutlineRenderer& renderer);
			/** 縁取りを付ける鏡 */
			void DrawTarget(MirrorOutlineTarget& target);
		};
	}
}
