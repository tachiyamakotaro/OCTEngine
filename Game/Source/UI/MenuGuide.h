/**
 * @file MenuGuide.h
 * @brief 画面の右下に出す操作の案内（「Ⓐ OK　Ⓑ BACK」または「Ⓑ BACK」）を、小さなウィンドウに入れて出す
 * @details 今まで StartStageMenu・StageSelectMenu・SoundOptionMenu がそれぞれ持っていた案内をまとめた。
 *          背景の上に直接文字を出さないように、帯なしの MenuWindow に入れる。文字には縁を付ける。
 *          右端をそろえて置くので、案内の数が変わってもウィンドウの大きさは自動で決まる。
 *          Place に UIGroupTransform を渡すと、濃さだけを使って置く（メニューのウィンドウと一緒に出たり消えたりする）。
 *          拡大率は使わない（START の中 ⇔ ステージセレクトを行き来するたびに、案内のウィンドウが縮んだり大きくなったりしないように）。
 *          A / B を押したら、持ち主のメニューが PressOk / PressBack を呼ぶ。押したボタンの絵（Ⓐ / Ⓑ）がポンと大きくなって戻る
 *          （UIFloatAnimation。動き方は ui_animation_preset::GuideButtonPress）。毎フレーム Update を呼ぶ。
 */
#pragma once
#include "Source/UI/Animation/UIAnimation.h"
#include "Source/UI/MenuWindow.h"
#include "Source/UI/UISprite.h"


namespace app
{
	namespace ui
	{
		/**
		 * @brief 案内に出すボタン
		 */
		enum class MenuGuideButtons
		{
			Back,		//!< Ⓑ BACK だけ
			OkAndBack,	//!< Ⓐ OK　Ⓑ BACK
		};


		/**
		 * @brief 操作の案内
		 */
		class MenuGuide
		{
		public:
			MenuGuide();
			~MenuGuide();
			MenuGuide(const MenuGuide&) = delete;
			MenuGuide& operator=(const MenuGuide&) = delete;

			/**
			 * @brief 画像を読み込んで置く（1回だけ）
			 * @param buttons 出すボタン
			 */
			void Init(MenuGuideButtons buttons);
			/** A を押した（Ⓐ の絵をポンと大きくする） */
			void PressOk();
			/** B を押した（Ⓑ の絵をポンと大きくする） */
			void PressBack();
			/** ポンのアニメーションを進める（毎フレーム呼ぶ） */
			void Update();
			/** ポンを止めて元の大きさにする（メニューを開いたとき） */
			void ResetPress();
			/**
			 * @brief 濃さをかけて置く（開閉のアニメーション中は毎フレーム呼ぶ）
			 * @param group 変形（濃さだけ使う。拡大の中心と拡大率は使わない）
			 */
			void Place(const UIGroupTransform& group);
			/** 描く */
			void Draw(RenderContext& rc);


		private:
			/** ボタンの絵と文字を右端から並べたときの位置と、まわりのウィンドウの形を決める */
			void Layout();


		private:
			/** Ⓐ OK を出すか */
			bool m_hasOk;
			/** Ⓐ / Ⓑ を押したときのポン（拡大率） */
			UIFloatAnimation m_okPress;
			UIFloatAnimation m_backPress;
			/** 案内のウィンドウの形 */
			MenuWindowShape m_shape;
			/** ボタンの絵と文字の真ん中の X（Ⓐ・OK・Ⓑ・BACK の順。変形をかける前） */
			float m_buttonAX;
			float m_labelOkX;
			float m_buttonBX;
			float m_labelBackX;
			/** 後ろのウィンドウ（帯なし） */
			MenuWindow m_window;
			/** Ⓐ と OK */
			UISprite m_buttonA;
			UISprite m_labelOk;
			/** Ⓑ と BACK */
			UISprite m_buttonB;
			UISprite m_labelBack;
		};
	}
}
