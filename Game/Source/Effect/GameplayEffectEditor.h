#pragma once
/**
 * @file GameplayEffectEditor.h
 * @brief インゲームのエフェクト（GameplayEffectPlayer）を調整する ImGui（デバッグウィンドウの「Effect」の中身）
 */


namespace app
{
	namespace effect
	{
		class GameplayEffectPlayer;
		struct DustMotionSetting;


		/**
		 * @brief インゲームのエフェクトを調整する ImGui
		 * @details ウィンドウは作らない（Begin / End はしない）。デバッグウィンドウの中で呼ぶ
		 */
		class GameplayEffectEditor
		{
		public:
			GameplayEffectEditor() = default;
			~GameplayEffectEditor() = default;
			/**
			 * @brief 調整項目と、出した煙の数を描く
			 * @param effectPlayer 調整するエフェクト
			 */
			void Draw(GameplayEffectPlayer& effectPlayer);

		private:
			/** 土ぼこりの大きさ・間隔・高さ */
			void DrawDust(GameplayEffectPlayer& effectPlayer);
			/** 煙の動き（広がる・上がる・止まる・大きくなる）。label は ImGui の見出し */
			void DrawMotion(const char* label, DustMotionSetting& motion);
		};
	}
}
