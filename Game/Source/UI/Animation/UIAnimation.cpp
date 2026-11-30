/**
 * @file UIAnimation.cpp
 * @brief UI の汎用アニメーション
 */
#include "stdafx.h"
#include "Source/UI/Animation/UIAnimation.h"
#include "Source/Core/Math/MathUtil.h"


namespace app
{
	namespace ui
	{
		namespace
		{
			/** EaseOutBack の行きすぎる強さ（1.70158 で約 10% 行きすぎる） */
			constexpr float OVERSHOOT = 1.70158f;
		}


		float ApplyEasing(const UIEasing easing, float t)
		{
			t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
			switch (easing)
			{
			case UIEasing::EaseIn:
				return t * t;
			case UIEasing::EaseOut:
				return 1.0f - (1.0f - t) * (1.0f - t);
			case UIEasing::EaseInOut:
				return math::SmoothStep(t);
			case UIEasing::EaseOutBack:
			{
				const float u = t - 1.0f;
				return 1.0f + (OVERSHOOT + 1.0f) * u * u * u + OVERSHOOT * u * u;
			}
			case UIEasing::Linear:
			default:
				return t;
			}
		}


		UIFloatAnimation::UIFloatAnimation(const UIAnimationParam& param)
			: m_param(param)
			, m_from(param.start)
			, m_elapsed(0.0f)
			, m_isPlaying(false)
		{}


		void UIFloatAnimation::SetParam(const UIAnimationParam& param)
		{
			m_param = param;
			Finish();
		}


		void UIFloatAnimation::Play()
		{
			PlayFrom(m_param.start);
		}


		void UIFloatAnimation::PlayFrom(const float from)
		{
			m_from = from;
			m_elapsed = 0.0f;
			m_isPlaying = true;
		}


		void UIFloatAnimation::Finish()
		{
			m_elapsed = m_param.duration;
			m_isPlaying = false;
		}


		void UIFloatAnimation::Update()
		{
			if (!m_isPlaying)
			{
				return;
			}
			m_elapsed += g_gameTime->GetFrameDeltaTime();
			if (m_elapsed >= m_param.duration)
			{
				Finish();
			}
		}


		float UIFloatAnimation::GetValue() const
		{
			if (!m_isPlaying)
			{
				return m_param.end;
			}
			const float duration = m_param.duration > 0.0f ? m_param.duration : 1.0f;
			const float rate = ApplyEasing(m_param.easing, m_elapsed / duration);
			return m_from + (m_param.end - m_from) * rate;
		}
	}
}
