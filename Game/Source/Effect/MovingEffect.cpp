/**
 * @file MovingEffect.cpp
 * @brief 動きながら大きさが変わるエフェクト1つ
 */
#include "stdafx.h"
#include "MovingEffect.h"

#include <cmath>


namespace app
{
	namespace effect
	{
		void MovingEffect::Play(const EffectID id, const Vector3& position, const float scale, const MovingEffectMotion& motion)
		{
			m_motion = motion;
			m_position = position;
			m_velocity = motion.velocity;
			m_baseScale = scale;
			m_time = 0.0f;

			// 読み込まれていなければ読み込む（もう読み込まれていれば何もしない）
			Load(id);
			m_effect.Init(ToNumber(id));
			m_effect.Play();
			// 再生した瞬間に位置と大きさを反映する（しないと最初の1フレームだけ原点に出る）
			ApplyToEffect();
		}


		void MovingEffect::Update()
		{
			const float deltaTime = g_gameTime->GetFrameDeltaTime();
			m_time += deltaTime;

			// 動く：出た瞬間の速さはだんだん落ちて止まる（ぱっと広がって、ふわっと止まる）
			// ずっと同じ速さ（constantVelocity）は止まらない（ゆっくり立ち昇り続ける）
			m_position.x += (m_velocity.x + m_motion.constantVelocity.x) * deltaTime;
			m_position.y += (m_velocity.y + m_motion.constantVelocity.y) * deltaTime;
			m_position.z += (m_velocity.z + m_motion.constantVelocity.z) * deltaTime;
			const float keep = std::exp(-m_motion.slowDown * deltaTime);
			m_velocity.x *= keep;
			m_velocity.y *= keep;
			m_velocity.z *= keep;

			ApplyToEffect();

			// エフェクトの再生が終わったら自分を消す（EffectEmitter と同じ）
			if (!m_effect.IsPlay())
			{
				DeleteGO(this);
			}
		}


		void MovingEffect::ApplyToEffect()
		{
			// 大きくなる：はじめは早く、だんだんゆっくり（イーズアウト）
			const float rate = m_motion.growTime > 0.0f ? std::fmin(m_time / m_motion.growTime, 1.0f) : 1.0f;
			const float ease = 1.0f - (1.0f - rate) * (1.0f - rate);
			const float scale = m_baseScale * (1.0f + (m_motion.growScaleRate - 1.0f) * ease);

			m_effect.SetPosition(m_position);
			m_effect.SetScale(Vector3(scale, scale, scale));
			m_effect.Update();
		}


		MovingEffect::MovingEffect()
			: m_effect()
			, m_motion()
			, m_position()
			, m_velocity()
			, m_baseScale(1.0f)
			, m_time(0.0f)
		{}
	}
}
