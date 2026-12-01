/**
 * @file GameplayEffectPlayer.cpp
 * @brief インゲームのエフェクト（プレイヤーの動きの土ぼこり）を出す
 */
#include "stdafx.h"
#include "GameplayEffectPlayer.h"

#include "EffectList.h"
#include "MovingEffect.h"
#include "Source/Actor/Character/CharacterStateMachine.h"
#include "Source/Actor/Character/Player/Player.h"
#include "Source/Actor/Character/Player/PlayerStateMachine.h"
#include "Source/Core/Math/MathUtil.h"
#include <cmath>


namespace
{
	/** まだステートを覚えていない */
	constexpr int NO_STATE = -1;
	/** ダッシュ中の小さな煙の、いちばん短い間隔（0 に近い値にしても、毎フレーム大量に出ないように） */
	constexpr float MIN_TRAIL_DUST_INTERVAL = 0.02f;

	using app::actor::PlayerStateID;
	using app::effect::PuffShape;

	/**
	 * ダッシュの土ぼこり：足元から後ろへ、だんだん小さくなりながら並べる
	 * （そのあとプレイヤーは前へ走り去るので、後ろに土ぼこりが残って「ぶわっと」蹴り出したように見える）
	 */
	constexpr PuffShape DASH_DUST[] =
	{
		{  0.0f,  6.0f,   0.0f, 0.8f },	// 足元
		{ 30.0f, 12.0f,  20.0f, 1.0f },
		{ 60.0f,  8.0f, -20.0f, 0.85f },
		{ 95.0f, 16.0f,  10.0f, 0.65f },
	};

	/**
	 * ダッシュ中の小さな煙：1回に1つずつ、この表の形を順番に使う
	 * （足元の少し後ろに、高さと奥行きを少しずつ変えて出す。走り去ったあとに小さな煙が点々と残る）
	 */
	constexpr PuffShape DASH_TRAIL_DUST[] =
	{
		{  8.0f, 4.0f,  10.0f, 1.0f },
		{ 14.0f, 9.0f, -12.0f, 0.8f },
		{  4.0f, 6.0f,   0.0f, 0.9f },
		{ 12.0f, 3.0f,  -4.0f, 0.75f },
	};
	/** DASH_TRAIL_DUST の数 */
	constexpr int DASH_TRAIL_DUST_COUNT = static_cast<int>(sizeof(DASH_TRAIL_DUST) / sizeof(DASH_TRAIL_DUST[0]));

	/**
	 * 壁ジャンプの土ぼこり（ほかのゲームの壁キックを参考にした）
	 * ・蹴った所にいちばん大きい煙（マリオの壁キックの、蹴った足元の煙）
	 * ・壁に沿って上下にも出す（セレステなどの、壁から土が散る感じ）
	 * ・跳ぶ方へも少しだけ吹き出す（蹴った勢いで、ほこりが壁から離れる）
	 */
	constexpr PuffShape WALL_KICK_DUST[] =
	{
		{  0.0f,   0.0f,   0.0f, 1.0f },	// 蹴った所
		{  0.0f,  35.0f,  15.0f, 0.7f },	// 壁に沿って上
		{  0.0f, -30.0f, -15.0f, 0.7f },	// 壁に沿って下
		{ 30.0f,  10.0f,   0.0f, 0.55f },	// 跳ぶ方へ
		{ 25.0f, -20.0f,  10.0f, 0.5f },	// 跳ぶ方の、少し下
	};


	/** プレイヤーの今のステート（ステートマシンがまだなければ NO_STATE） */
	int GetStateID(const app::actor::Player& player)
	{
		const app::actor::CharacterStateMachine* stateMachine = player.GetStateMachine();
		return stateMachine != nullptr ? stateMachine->GetCurrentStateID() : NO_STATE;
	}


	/** ステートの番号か */
	constexpr int ToID(const PlayerStateID id)
	{
		return static_cast<int>(id);
	}
}


namespace app
{
	namespace effect
	{
		void GameplayEffectPlayer::Reset(const actor::Player& player)
		{
			// 使うエフェクトを読み込んでおく（最初に出したときに止まらないように。もう読み込まれていれば何もしない）
			Load(EffectID::Smoke);
			m_prevStateID = GetStateID(player);
			m_trailDustTimer = 0.0f;
		}


		void GameplayEffectPlayer::Update(const float deltaTime, const actor::Player& player)
		{
			const int stateID = GetStateID(player);
			if (m_prevStateID == NO_STATE)
			{
				// まだ覚えていなければ、覚えるだけ
				m_prevStateID = stateID;
				return;
			}

			if (isEnabled)
			{
				if (stateID != m_prevStateID)
				{
					OnPlayerStateChanged(m_prevStateID, stateID, player);
				}
				if (stateID == ToID(PlayerStateID::Dash))
				{
					UpdateDashTrail(deltaTime, player);
				}
			}
			m_prevStateID = stateID;
		}


		void GameplayEffectPlayer::OnPlayerStateChanged(const int prevStateID, const int stateID, const actor::Player& player)
		{
			// 助走から最高速に届いた瞬間（着地からそのままダッシュを続けるときは出さない）
			if (prevStateID == ToID(PlayerStateID::Run) && stateID == ToID(PlayerStateID::Dash))
			{
				PlayDashDust(player);
			}
			// ダッシュ中の小さな煙は、ダッシュになってから1間隔あけて出し始める（上の土ぼこりと重ならないように）
			if (stateID == ToID(PlayerStateID::Dash))
			{
				m_trailDustTimer = dashTrailDustInterval;
			}
			// 壁をずり落ちている間にジャンプした = 壁ジャンプ
			if (prevStateID == ToID(PlayerStateID::WallSlide) && stateID == ToID(PlayerStateID::Jump))
			{
				PlayWallKickDust(player);
			}
		}


		void GameplayEffectPlayer::UpdateDashTrail(const float deltaTime, const actor::Player& player)
		{
			m_trailDustTimer -= deltaTime;
			if (m_trailDustTimer > 0.0f)
			{
				return;
			}
			m_trailDustTimer += math::Max(dashTrailDustInterval, MIN_TRAIL_DUST_INTERVAL);
			PlayDashTrailDust(player);
		}


		void GameplayEffectPlayer::PlayDashDust(const actor::Player& player)
		{
			if (dashDustScale <= 0.0f)
			{
				return;
			}
			// 足元から、向いている方と逆（後ろ）へ並べる
			const int backDirection = -player.GetFacing();
			for (const PuffShape& shape : DASH_DUST)
			{
				PlayPuff(player.GetWorldPosition(), backDirection, dashDustScale, shape, dashDustMotion);
			}
		}


		void GameplayEffectPlayer::PlayDashTrailDust(const actor::Player& player)
		{
			if (dashTrailDustScale <= 0.0f)
			{
				return;
			}
			// 足元の少し後ろに、表の形を順番に使って1つ出す
			const PuffShape& shape = DASH_TRAIL_DUST[m_trailDustCount % DASH_TRAIL_DUST_COUNT];
			PlayPuff(player.GetWorldPosition(), -player.GetFacing(), dashTrailDustScale, shape, dashTrailDustMotion);
			++m_trailDustCount;
		}


		void GameplayEffectPlayer::PlayWallKickDust(const actor::Player& player)
		{
			if (wallKickDustScale <= 0.0f)
			{
				return;
			}
			// 壁ジャンプした直後は、もう跳ぶ方を向いているので、壁はその逆にある
			const int wallDirection = -player.GetFacing();
			// 蹴った所：体の横の、壁に触れている面。高さは蹴った足のあたり
			// （ステートが変わったフレームは、まだ壁のそばにいる。跳ぶ速さが入るのは次のフレームから）
			Vector3 kickPoint = player.GetWorldPosition();
			kickPoint.x += player.GetPlayerParameter().bodyWidth * 0.5f * static_cast<float>(wallDirection);
			kickPoint.y += wallKickDustHeight;
			// 壁から離れる方（跳ぶ方）へ並べる
			for (const PuffShape& shape : WALL_KICK_DUST)
			{
				PlayPuff(kickPoint, -wallDirection, wallKickDustScale, shape, wallKickDustMotion);
			}
		}


		void GameplayEffectPlayer::PlayPuff(const Vector3& origin, const int direction, const float baseScale, const PuffShape& shape,
			const DustMotionSetting& motionSetting)
		{
			const float offsetX = shape.forward * static_cast<float>(direction);
			const float offsetY = shape.up;
			const Vector3 position(origin.x + offsetX, origin.y + offsetY, origin.z + shape.depth);

			// 広がる向き：基準の位置から煙への向き（基準の位置にある煙は、上へだけ上がる）
			// それに、決めた向きへ流れる速さ（driftSpeed）と、上がる速さ（riseSpeed）を足す
			const float length = std::sqrt(offsetX * offsetX + offsetY * offsetY);
			const float spreadX = length > 0.001f ? offsetX / length : 0.0f;
			const float spreadY = length > 0.001f ? offsetY / length : 0.0f;

			MovingEffectMotion motion;
			motion.velocity = Vector3(
				spreadX * motionSetting.spreadSpeed + motionSetting.driftSpeed * static_cast<float>(direction),
				spreadY * motionSetting.spreadSpeed + motionSetting.riseSpeed,
				0.0f);
			motion.slowDown = motionSetting.slowDown;
			motion.growScaleRate = motionSetting.growScaleRate;
			motion.growTime = motionSetting.growTime;
			motion.constantVelocity = Vector3(0.0f, motionSetting.floatSpeed, 0.0f);

			// MovingEffect は煙が消えると自分で DeleteGO される
			MovingEffect* puff = NewGO<MovingEffect>(0);
			puff->Play(EffectID::Smoke, position, baseScale * shape.scaleRate, motion);
			++m_puffCount;
		}


		GameplayEffectPlayer::GameplayEffectPlayer()
			: m_prevStateID(NO_STATE)
			, m_trailDustTimer(0.0f)
			, m_trailDustCount(0)
			, m_puffCount(0)
		{}
	}
}
