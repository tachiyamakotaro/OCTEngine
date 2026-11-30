/**
 * @file UIPopupAnimation.cpp
 * @brief 拡大縮小で出し入れするアニメーション
 */
#include "stdafx.h"
#include "Source/UI/Animation/UIPopupAnimation.h"
#include "Source/UI/Animation/UIAnimationPreset.h"


namespace app
{
	namespace ui
	{
		UIPopupAnimation::UIPopupAnimation()
			: m_state(State::Closed)
			, m_scale(ui_animation_preset::WindowOpenScale())
			, m_alpha(ui_animation_preset::WindowOpenAlpha())
		{}


		void UIPopupAnimation::Open()
		{
			if (m_state == State::Opening || m_state == State::Opened)
			{
				return;
			}
			// 閉じている途中なら、今の大きさ・濃さから開く（閉じているなら、開き始めの大きさ・濃さから）
			const bool isClosing = m_state == State::Closing;
			const float scale = m_scale.GetValue();
			const float alpha = m_alpha.GetValue();
			m_scale.SetParam(ui_animation_preset::WindowOpenScale());
			m_alpha.SetParam(ui_animation_preset::WindowOpenAlpha());
			if (isClosing)
			{
				m_scale.PlayFrom(scale);
				m_alpha.PlayFrom(alpha);
			}
			else
			{
				m_scale.Play();
				m_alpha.Play();
			}
			m_state = State::Opening;
		}


		void UIPopupAnimation::Close()
		{
			if (m_state == State::Closing || m_state == State::Closed)
			{
				return;
			}
			// 今の大きさ・濃さから小さくする
			const float scale = m_scale.GetValue();
			const float alpha = m_alpha.GetValue();
			m_scale.SetParam(ui_animation_preset::WindowCloseScale());
			m_alpha.SetParam(ui_animation_preset::WindowCloseAlpha());
			m_scale.PlayFrom(scale);
			m_alpha.PlayFrom(alpha);
			m_state = State::Closing;
		}


		void UIPopupAnimation::Hide()
		{
			m_scale.Finish();
			m_alpha.Finish();
			m_state = State::Closed;
		}


		void UIPopupAnimation::Update()
		{
			if (m_state != State::Opening && m_state != State::Closing)
			{
				return;
			}
			m_scale.Update();
			m_alpha.Update();
			// 大きさも濃さも動き終わったら、開ききった・閉じきった
			if (m_scale.IsPlaying() || m_alpha.IsPlaying())
			{
				return;
			}
			m_state = m_state == State::Opening ? State::Opened : State::Closed;
		}


		UIGroupTransform UIPopupAnimation::MakeTransform(const Vector2& pivot) const
		{
			UIGroupTransform group;
			group.pivot = pivot;
			group.scale = m_scale.GetValue();
			// 閉じているときは見えない（濃さ 0）
			group.alpha = m_state == State::Closed ? 0.0f : m_alpha.GetValue();
			return group;
		}


		UIGroupTransform UIPopupAnimation::MakeFadeOutOnlyTransform(const Vector2& pivot) const
		{
			UIGroupTransform group;
			group.pivot = pivot;
			group.scale = 1.0f;
			switch (m_state)
			{
			case State::Closing:
				group.alpha = m_alpha.GetValue();
				break;
			case State::Closed:
				group.alpha = 0.0f;
				break;
			default:
				// 開いている途中・開いている：はじめから濃い
				group.alpha = 1.0f;
				break;
			}
			return group;
		}
	}
}
