/**
 * @file UIAnimation.h
 * @brief UI の汎用アニメーション（ある値を、決めた時間で、決めた動き方で変える）
 * @details 拡大率・濃さ・位置の X や Y など、float 1つで表せる物なら何にでも使う。
 *          UIAnimationParam で「どこから（start）・どこへ（end）・何秒で（duration）・どう動くか（easing）」を決め、
 *          Play で動き始め、毎フレーム Update で進め、GetValue で今の値を受け取って、絵を置くときに使う。
 *          何の絵を動かすかは知らない（値を計算するだけ）。絵は呼んだ側が置く（UISprite::Place など）。
 *
 *          使い方（ボタンを押したときに、ポンと大きくなって戻る）
 *              UIFloatAnimation m_press(ui_animation_preset::ButtonPress());   // 1.3 → 1.0 を 0.2 秒
 *              m_press.Play();                                                // 押したとき
 *              m_press.Update();                                              // 毎フレーム
 *              sprite.Place(x, y, m_press.GetValue(), color);                 // 今の拡大率で置く
 *
 *          動いていないとき（Play する前・動き終わったあと）の値は end。
 *          よく使う動き（ボタンを押したときなど）の設定は UIAnimationPreset.h にまとめる。
 */
#pragma once


namespace app
{
	namespace ui
	{
		/**
		 * @brief 動き方（時間の割合 0 〜 1 を、値の割合に変える）
		 */
		enum class UIEasing
		{
			Linear,		//!< 同じ速さ
			EaseIn,		//!< 最初はゆっくり、だんだん速く
			EaseOut,	//!< 最初は速く、だんだんゆっくり
			EaseInOut,	//!< ゆっくり始まって、ゆっくり止まる
			EaseOutBack,//!< 最初は速く、少し行きすぎてから止まる（ポンと出る）
		};


		/**
		 * @brief 時間の割合（0 〜 1）に動き方をかける
		 * @return 値の割合（EaseOutBack のときは途中で 1 を少し越える）
		 */
		float ApplyEasing(UIEasing easing, float t);


		/**
		 * @brief アニメーションの決まり
		 */
		struct UIAnimationParam
		{
			/** 始めの値 */
			float start = 0.0f;
			/** 終わりの値（動いていないときもこの値） */
			float end = 1.0f;
			/** かける時間（秒） */
			float duration = 0.2f;
			/** 動き方 */
			UIEasing easing = UIEasing::Linear;
		};


		/**
		 * @brief float 1つのアニメーション
		 */
		class UIFloatAnimation
		{
		public:
			explicit UIFloatAnimation(const UIAnimationParam& param = UIAnimationParam());

			/** 決まりを変える（動いている途中なら止めて、end の値にする） */
			void SetParam(const UIAnimationParam& param);
			/** start から end へ動き始める（動いている途中でも、もう一度 start から） */
			void Play();
			/**
			 * @brief 決めた値から end へ動き始める（途中で向きを変えるときに、値が飛ばないように）
			 * @param from 始めの値（ふつうは今の GetValue）
			 */
			void PlayFrom(float from);
			/** すぐに end の値にして止める */
			void Finish();
			/** 時間を進める（毎フレーム呼ぶ） */
			void Update();

			/** 今の値 */
			float GetValue() const;
			/** 動いている途中か */
			bool IsPlaying() const { return m_isPlaying; }


		private:
			/** 決まり */
			UIAnimationParam m_param;
			/** 今動いている、始めの値（Play なら start、PlayFrom なら渡した値） */
			float m_from;
			/** 動き始めてからの時間（秒） */
			float m_elapsed;
			/** 動いている途中か */
			bool m_isPlaying;
		};
	}
}
