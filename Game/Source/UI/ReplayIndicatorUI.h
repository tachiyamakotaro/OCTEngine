/**
 * @file ReplayIndicatorUI.h
 * @brief リプレイの再生中に、画面の左上に出す「● リプレイ中」の表示
 * @details 見た目
 *          ・暗い半透明の板の上に、赤い丸と「リプレイ中」の文字を並べる（録画中のランプのような見た目）
 *          ・赤い丸はゆっくり点滅する（再生が一時停止していても点滅は続ける。止まって見えると固まったように見えるため）
 *          ・ふつうに遊んでいるときは何も出さない
 *
 *          デバッグ表示（F4）を消していても出す（ゲームの画像として描くので、ImGui とは別）。
 *          時間制限の表示とかぶらないように、画面の左上に置く。丸く閉じるフェードより手前に出す。
 *          座標は画面の真ん中が原点、上が +Y（画面は 1920x1080）。画像は Assets/sprite/replay/。
 */
#pragma once
#include "Source/UI/UISprite.h"


namespace app
{
	namespace ui
	{
		/**
		 * @brief 「● リプレイ中」の表示
		 */
		class ReplayIndicatorUI
		{
		public:
			ReplayIndicatorUI();
			~ReplayIndicatorUI() = default;

			/** 画像を読み込む（シーンの Start で1回） */
			void Init();
			/**
			 * @brief 毎フレームの更新
			 * @param isReplaying リプレイを再生中か（false なら何も出さない）
			 * @param deltaTime 経過時間（点滅用。リプレイの一時停止中も進める今のフレームの時間）
			 */
			void Update(bool isReplaying, float deltaTime);
			/** 描く（シーンの Render の最後のほうで呼ぶ） */
			void Render(RenderContext& rc);

		private:
			/** 暗い半透明の板 */
			UISprite m_plate;
			/** 赤い丸 */
			UISprite m_dot;
			/** 「リプレイ中」の文字 */
			UISprite m_text;
			/** 出すか */
			bool m_isVisible;
			/** 点滅の時間 */
			float m_blinkTimer;
		};
	}
}
