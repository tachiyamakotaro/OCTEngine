/**
 * @file MovingEffect.h
 * @brief 動きながら大きさが変わるエフェクト1つ
 * @details ・エンジンの EffectEmitter は出した位置と大きさのまま再生するだけなので、
 *            このクラスは、出た瞬間の速さで動き出して少しずつ止まり、同時に大きさを変えていく。
 *            どんなエフェクト（.efk）にも使える（今はダッシュ・壁ジャンプの土ぼこりで使っている）。
 *          ・EffectEmitter と同じく、エフェクトの再生が終わったら自分で DeleteGO する（外からポインタを持たない）。
 *          ・どのエフェクトかは EffectID（EffectList.h）で指定する。読み込まれていなければ Play の中で読み込むが、
 *            最初に出したときに止まらないように、使う側の Start などで effect::Load しておくとよい。
 *          ・EffectEmitter（エンジン）に足さずにゲーム側に作ったのは、動き方（速さの落ち方・大きくなり方）が
 *            ゲームの演出で、エンジンには入れない方がよいため。
 */
#pragma once
#include "EffectList.h"


namespace app
{
	namespace effect
	{
		/**
		 * @brief エフェクトの動き方
		 */
		struct MovingEffectMotion
		{
			/** 出た瞬間の速さ（だんだん遅くなって止まる） */
			Vector3 velocity;
			/** 速さの落ち方（1 秒あたり。大きいほどすぐ止まる。進む距離はおよそ 速さ ÷ この値） */
			float slowDown = 3.0f;
			/** 最後に何倍の大きさになるか（1 で変わらない。1 より小さいと小さくなる） */
			float growScaleRate = 1.0f;
			/** 大きくなるのにかける時間（秒。はじめは早く、だんだんゆっくり大きくなる） */
			float growTime = 0.5f;
			/**
			 * @brief ずっと同じ速さで動き続ける速さ（遅くならない）
			 * @details 煙がゆっくり立ち昇り続ける・風に流され続ける、のように使う。velocity とは別に毎フレーム足す
			 */
			Vector3 constantVelocity;
		};


		/**
		 * @brief 動きながら大きさが変わるエフェクト1つ
		 */
		class MovingEffect : public IGameObject
		{
		public:
			/**
			 * @brief エフェクトを出す（NewGO した直後に呼ぶ）
			 * @param id どのエフェクトか
			 * @param position 出す位置
			 * @param scale 出た瞬間の大きさ
			 * @param motion 動き方
			 */
			void Play(EffectID id, const Vector3& position, float scale, const MovingEffectMotion& motion);
			void Update() override;

		public:
			MovingEffect();
			~MovingEffect() override = default;

		private:
			/** 今の位置と大きさをエフェクトに渡す */
			void ApplyToEffect();

		private:
			/** エフェクト */
			Effect m_effect;
			/** 動き方 */
			MovingEffectMotion m_motion;
			/** 今の位置 */
			Vector3 m_position;
			/** 今の速さ */
			Vector3 m_velocity;
			/** 出た瞬間の大きさ */
			float m_baseScale;
			/** 出てからの時間 */
			float m_time;
		};
	}
}
