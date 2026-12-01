/**
 * @file Player.cpp
 * @brief プレイヤー（探検家）
 */
#include "stdafx.h"
#include "Player.h"
#include "PlayerStateMachine.h"
#include "PlayerStatus.h"
#include "Source/Core/Math/MathUtil.h"


namespace app
{
	namespace actor
	{
		namespace
		{
			/**
			 * @brief アニメーションデータ（PlayerAnimation と並びを合わせる）
			 * @note 今は探検家の女の子（JustCreate Stylized Female）。Assets/animData/player/ の tka を使う
			 *       モデルとボーンの並びが同じ tka しか使えない（ユニティちゃんの tka と Assets/animData/player/ の tka は混ぜない）
			 */
			const AnimationData PLAYER_ANIMATION_DATA[] =
			{
				{ "Assets/animData/player/Player_Idle.tka",        true },	// Idle
				{ "Assets/animData/player/Player_Walk.tka",        true },	// Run       ふだんの移動は歩き
				{ "Assets/animData/player/Player_Jump.tka",        false },	// Jump
				{ "Assets/animData/player/Player_Fall.tka",        true },	// Fall
				{ "Assets/animData/player/Player_Idle.tka",        true },	// Crouch    ★仮
				{ "Assets/animData/player/Player_HangingIdle.tka", true },	// LedgeHang
				{ "Assets/animData/player/Player_Climb.tka",       false },	// ClimbUp
				{ "Assets/animData/player/Player_FallDamage.tka",  false },	// HardLand
				{ "Assets/animData/player/Player_FallDeath.tka",   false },	// Dead
				{ "Assets/animData/player/Player_PullIdle.tka",    true },	// GrabIdle
				{ "Assets/animData/player/Player_Push.tka",        true },	// Push
				{ "Assets/animData/player/Player_PullObject.tka",  true },	// Pull
				{ "Assets/animData/player/Player_Run.tka",         true },	// Dash      走り
				{ "Assets/animData/player/Player_WallSlide_R.tka", true },	// WallSlideRight 右向き
				{ "Assets/animData/player/Player_WallSlide_L.tka", true },	// WallSlideLeft  左向き（右向きの左右反転）
			};

			// ユニティちゃん … コメントアウト（戻すときは上の表と入れ替える）
			//const AnimationData PLAYER_ANIMATION_DATA[] =
			//{
			//	{ "Assets/animData/idle.tka", true },	// Idle
			//	{ "Assets/animData/run.tka",  true },	// Run
			//	{ "Assets/animData/jump.tka", false },	// Jump
			//	{ "Assets/animData/jump.tka", false },	// Fall      ★仮
			//	{ "Assets/animData/idle.tka", true },	// Crouch    ★仮
			//	{ "Assets/animData/idle.tka", true },	// LedgeHang ★仮
			//	{ "Assets/animData/walk.tka", false },	// ClimbUp   ★仮
			//	{ "Assets/animData/idle.tka", false },	// HardLand  ★仮
			//	{ "Assets/animData/idle.tka", false },	// Dead      ★仮
			//	{ "Assets/animData/idle.tka", true },	// GrabIdle  ★仮
			//	{ "Assets/animData/walk.tka", true },	// Push      ★仮
			//	{ "Assets/animData/walk.tka", true },	// Pull      ★仮
			//	{ "Assets/animData/run.tka",  true },	// Dash      ★仮
			//	{ "Assets/animData/jump.tka", false },	// WallSlideRight ★仮
			//	{ "Assets/animData/jump.tka", false },	// WallSlideLeft  ★仮
			//};

			static_assert(
				sizeof(PLAYER_ANIMATION_DATA) / sizeof(PLAYER_ANIMATION_DATA[0]) == static_cast<size_t>(PlayerAnimation::Num),
				"PLAYER_ANIMATION_DATA の数が PlayerAnimation と合っていません");

			/** モデルデータ（探検家の女の子。UE から書き出したので Z が上） */
			const ModelData PLAYER_MODEL_DATA =
			{
				"Assets/modelData/player/player.tkm",
				PLAYER_ANIMATION_DATA,
				static_cast<int>(PlayerAnimation::Num),
				enModelUpAxisZ,
			};

			// ユニティちゃん … コメントアウト（戻すときは上と入れ替える）
			//const ModelData PLAYER_MODEL_DATA =
			//{
			//	"Assets/modelData/unityChan.tkm",
			//	PLAYER_ANIMATION_DATA,
			//	static_cast<int>(PlayerAnimation::Num),
			//	enModelUpAxisY,
			//};

			// Remy（Mixamo）… 使わなくなったのでコメントアウト
			//const ModelData PLAYER_MODEL_DATA =
			//{
			//	"Assets/modelData/player/Player_remy.tkm",
			//	PLAYER_ANIMATION_DATA,
			//	static_cast<int>(PlayerAnimation::Num),
			//	enModelUpAxisZ,
			//};
		}


		void Player::SetInputDevice(const input::IInputDevice* device)
		{
			m_playerController.SetInputDevice(device);
		}


		void Player::SetMirrored(const bool isMirrored)
		{
			m_playerController.SetMirrorX(isMirrored);
			SetFacing(isMirrored ? -1 : 1);
		}


		bool Player::Start()
		{
			// モデルを先に読み込んでおくと、最初のステートの Enter でアニメーションが再生される
			InitModel(PLAYER_MODEL_DATA);
			return CharacterBase::Start();
		}


		void Player::Render(RenderContext& rc)
		{
			// 無敵中は点滅させる（消す番のときは、モデルも鏡に映った像も描かない）
			if (IsBlinkHidden())
			{
				return;
			}
			CharacterBase::Render(rc);
		}


		bool Player::IsBlinkHidden() const
		{
			const PlayerStatus* status = GetStatus<PlayerStatus>();
			if (status == nullptr || status->IsDead() || !status->IsInvincible())
			{
				return false;
			}
			const float interval = m_parameter.blinkInterval;
			if (interval <= 0.0f)
			{
				return false;
			}
			// 残り時間を間隔で区切って、奇数番目のときだけ消す
			// （残り時間が 0 に近づくと 0 番目＝見える番になるので、点滅の終わりは必ず見えた状態になる）
			const int step = static_cast<int>(status->GetInvincibleTimer() / interval);
			return (step % 2) == 1;
		}


		std::unique_ptr<CharacterStatus> Player::CreateStatus()
		{
			return std::make_unique<PlayerStatus>(m_parameter.invincibleTime);
		}


		std::unique_ptr<CharacterStateMachine> Player::CreateStateMachine()
		{
			return std::make_unique<PlayerStateMachine>(this);
		}


		void Player::SetGrabbing(const bool isGrabbing, const float objectOffsetX)
		{
			m_isGrabbing = isGrabbing;
			m_grabObjectOffsetX = objectOffsetX;
		}


		void Player::NotifyObjectRotated()
		{
			m_rotateActionTimer = m_parameter.rotateActionTime;
		}


		void Player::UpdateModel()
		{
			// 歩き・ダッシュ：足の動きと進む速さを合わせる。崖登り：登る速さを変える。ほかは元の速さ
			// ※ 助走中は歩き → ダッシュのアニメーションに混ぜ変えている途中なので、ダッシュも速さに合わせる
			float speed = 1.0f;
			switch (static_cast<PlayerAnimation>(GetCurrentAnimation()))
			{
			case PlayerAnimation::Run:     speed = GetRunAnimationSpeed();          break;
			case PlayerAnimation::Dash:    speed = GetRunAnimationSpeed();          break;
			case PlayerAnimation::ClimbUp: speed = m_parameter.climbAnimationSpeed; break;
			default: break;
			}
			SetAnimationSpeed(speed);

			CharacterBase::UpdateModel();
		}


		float Player::GetRunAnimationSpeed() const
		{
			// 助走で走りより速くなっている間は、速さに合わせてダッシュの再生速度に近づける（足がすべらないように）
			const float speedRange = m_parameter.dashSpeed - m_parameter.runSpeed;
			if (speedRange <= 0.0f)
			{
				return m_parameter.runAnimationSpeed;
			}
			const float moveSpeed = math::Abs(GetController().GetVelocity().x);
			const float rate = math::Clamp01((moveSpeed - m_parameter.runSpeed) / speedRange);
			return math::Lerp(m_parameter.runAnimationSpeed, m_parameter.dashAnimationSpeed, rate);
		}


		void Player::UpdateCommand(const float deltaTime)
		{
			m_playerController.Update(m_command);

			// 鏡を回す動きの残り時間（ステートの更新より前に減らす）
			if (m_rotateActionTimer > 0.0f)
			{
				m_rotateActionTimer -= deltaTime;
			}
		}


		Player::Player()
			: m_parameter()
			, m_playerController(nullptr)
			, m_isGrabbing(false)
			, m_grabObjectOffsetX(0.0f)
			, m_rotateActionTimer(0.0f)
		{}
	}
}
