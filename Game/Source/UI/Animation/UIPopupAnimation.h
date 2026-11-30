/**
 * @file UIPopupAnimation.h
 * @brief ウィンドウを「ポンと大きくなって出る・小さくなって消える」ように出し入れするアニメーション
 * @details 状態：閉じている → Open → 開いている途中 → 開いている → Close → 閉じている途中 → 閉じている
 *            開く … 拡大率は 0.8 から少し行きすぎて 1 に戻る（EaseOutBack）。だんだん濃くなる
 *            閉じる … 少し小さくなりながら消える（EaseIn）
 *          拡大率と濃さは、汎用の UIFloatAnimation を2つ使って動かす（動き方は UIAnimationPreset.h の WindowOpen～ / WindowClose～）。
 *          開いている途中で閉じても、閉じている途中で開いても、今の大きさ・濃さから続けて動く（値が飛ばない）。
 *          今の拡大率と濃さは MakeTransform（UIGroupTransform）で受け取って、ウィンドウと中身を置くのに使う。
 *          閉じている途中も IsVisible は true なので、持ち主は閉じきるまで描き続ける。
 *          毎フレーム Update を呼ぶ。ウィンドウ以外の UI にも使えるように、何を動かすかは知らない。
 */
#pragma once
#include "Source/UI/Animation/UIAnimation.h"
#include "Source/UI/UIGroupTransform.h"


namespace app
{
	namespace ui
	{
		/**
		 * @brief 拡大縮小で出し入れするアニメーション
		 */
		class UIPopupAnimation
		{
		public:
			UIPopupAnimation();

			/** 開き始める（閉じている途中でも、今の大きさから開く） */
			void Open();
			/** 閉じ始める（開いている途中でも、今の大きさから閉じる） */
			void Close();
			/** すぐに閉じた状態にする（アニメーションしない） */
			void Hide();
			/** 時間を進める（毎フレーム呼ぶ） */
			void Update();

			/** 見えているか（開いている・開いている途中・閉じている途中） */
			bool IsVisible() const { return m_state != State::Closed; }
			/** 開ききっているか */
			bool IsOpened() const { return m_state == State::Opened; }
			/**
			 * @brief 今の拡大率と濃さ
			 * @param pivot 拡大の中心（ふつうはウィンドウの真ん中）
			 */
			UIGroupTransform MakeTransform(const Vector2& pivot) const;
			/**
			 * @brief 閉じるときだけ薄くなる変形（拡大率はいつも 1。開くときは、はじめから濃い）
			 * @details 画面を行き来しても同じ場所に同じ物が出る UI（右下の操作の案内など）に使う。
			 *          開くたびに薄い所から出てくると、行き来するたびにちらついて見えるため
			 */
			UIGroupTransform MakeFadeOutOnlyTransform(const Vector2& pivot) const;


		private:
			/** 状態 */
			enum class State
			{
				Closed,		//!< 閉じている（描かない）
				Opening,	//!< 開いている途中
				Opened,		//!< 開いている
				Closing,	//!< 閉じている途中
			};


		private:
			State m_state;
			/** 拡大率 */
			UIFloatAnimation m_scale;
			/** 濃さ */
			UIFloatAnimation m_alpha;
		};
	}
}
