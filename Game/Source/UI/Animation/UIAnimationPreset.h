/**
 * @file UIAnimationPreset.h
 * @brief よく使う UI のアニメーションの決まり（UIAnimationParam）をまとめた所
 * @details 同じ動きをいろいろな画面で使うときは、ここに足して使い回す（速さをそろえる・まとめて調整できるように）。
 */
#pragma once
#include "Source/UI/Animation/UIAnimation.h"


namespace app
{
	namespace ui
	{
		namespace ui_animation_preset
		{
			/**
			 * @brief ボタンを押したとき：ポンと大きく（1.3 倍）なって、0.2 秒でなめらかに元に戻る（拡大率に使う）
			 * @details ステージセレクトの十字キーの絵（案内の Ⓐ / Ⓑ は GuideButtonPress）
			 */
			inline UIAnimationParam ButtonPress()
			{
				UIAnimationParam param;
				param.start = 1.3f;
				param.end = 1.0f;
				param.duration = 0.2f;
				param.easing = UIEasing::EaseInOut;
				return param;
			}

			/**
			 * @brief 案内の Ⓐ / Ⓑ を押したとき：少しだけ大きく（1.15 倍）なって、0.5 秒でゆっくり元に戻る（拡大率に使う）
			 * @details ButtonPress より控えめ・ゆっくり（案内はいつも目に入る所にあるので、目立ちすぎないように）
			 */
			inline UIAnimationParam GuideButtonPress()
			{
				UIAnimationParam param;
				param.start = 1.15f;
				param.end = 1.0f;
				param.duration = 0.3f;
				param.easing = UIEasing::EaseInOut;
				return param;
			}

			/** ウィンドウが開くとき（拡大率）：0.8 倍から、少し行きすぎて 1 倍に */
			inline UIAnimationParam WindowOpenScale()
			{
				UIAnimationParam param;
				param.start = 0.8f;
				param.end = 1.0f;
				param.duration = 0.22f;
				param.easing = UIEasing::EaseOutBack;
				return param;
			}

			/** ウィンドウが開くとき（濃さ）：大きさより早く濃くなりきる */
			inline UIAnimationParam WindowOpenAlpha()
			{
				UIAnimationParam param;
				param.start = 0.0f;
				param.end = 1.0f;
				param.duration = 0.22f * 0.6f;
				param.easing = UIEasing::EaseInOut;
				return param;
			}

			/** ウィンドウが閉じるとき（拡大率）：0.85 倍まで、だんだん速く小さく */
			inline UIAnimationParam WindowCloseScale()
			{
				UIAnimationParam param;
				param.start = 1.0f;
				param.end = 0.85f;
				param.duration = 0.14f;
				param.easing = UIEasing::EaseIn;
				return param;
			}

			/** ウィンドウが閉じるとき（濃さ）：大きさと同じ時間で消える */
			inline UIAnimationParam WindowCloseAlpha()
			{
				UIAnimationParam param;
				param.start = 1.0f;
				param.end = 0.0f;
				param.duration = 0.14f;
				param.easing = UIEasing::Linear;
				return param;
			}
		}
	}
}
