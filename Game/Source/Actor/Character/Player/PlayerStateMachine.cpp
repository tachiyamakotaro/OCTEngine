/**
 * @file PlayerStateMachine.cpp
 * @brief プレイヤーのステートマシン
 */
#include "stdafx.h"
#include "PlayerStateMachine.h"
#include "Player.h"
#include "PlayerParameter.h"
#include "PlayerState.h"
#include "Source/Actor/Character/CharacterStatus.h"
#include "Source/Core/Math/MathUtil.h"


namespace app
{
	namespace actor
	{
		Player& PlayerStateMachine::GetPlayer() const
		{
			return *m_player;
		}


		const PlayerParameter& PlayerStateMachine::GetParam() const
		{
			return m_player->GetPlayerParameter();
		}


		const CharacterCommand& PlayerStateMachine::GetCommand() const
		{
			return m_player->GetCommand();
		}


		CharacterController& PlayerStateMachine::GetController() const
		{
			return m_player->GetController();
		}


		void PlayerStateMachine::ChangeState(const PlayerStateID stateID)
		{
			CharacterStateMachine::ChangeState(static_cast<int>(stateID));
		}


		PlayerStateID PlayerStateMachine::GetCurrentPlayerStateID() const
		{
			return static_cast<PlayerStateID>(GetCurrentStateID());
		}


		void PlayerStateMachine::ConsumeJump()
		{
			m_jumpBufferTimer = 0.0f;
			m_coyoteTimer = 0.0f;
		}


		bool PlayerStateMachine::WantsToGrabLedge() const
		{
			if (m_ledgeCooldownTimer > 0.0f)
			{
				return false;
			}
			const CharacterCommand& command = GetCommand();
			// 下を押している間はつかまない（わざと下に落ちたいとき用）
			if (command.down)
			{
				return false;
			}
			return GetParam().isAutoLedgeGrab || command.grabHold;
		}


		bool PlayerStateMachine::TryFindLedge()
		{
			const PlayerParameter& param = GetParam();
			LedgeQuery query;
			query.reach = param.ledgeGrabReach;
			query.above = param.ledgeGrabAbove;
			query.below = param.ledgeGrabBelow;
			return GetController().FindLedge(m_player->GetFacing(), query, m_ledge);
		}


		void PlayerStateMachine::StartLedgeCooldown()
		{
			m_ledgeCooldownTimer = GetParam().ledgeRegrabCooldown;
		}


		float PlayerStateMachine::GetFallDistance() const
		{
			const float distance = m_airPeakY - GetController().GetPosition().y;
			return distance > 0.0f ? distance : 0.0f;
		}


		void PlayerStateMachine::UpdateFacingFromInput()
		{
			// 壁ジャンプの直後は、壁に向かって倒したままでも、跳んだ方を向いたままにする
			if (IsWallJumpLocked())
			{
				return;
			}
			const CharacterCommand& command = GetCommand();
			if (command.HasMoveInput())
			{
				m_player->SetFacing(command.moveX > 0.0f ? 1 : -1);
			}
		}


		void PlayerStateMachine::ApplyGroundMove(const float deltaTime)
		{
			const PlayerParameter& param = GetParam();
			ApplyHorizontalMove(GetCommand().moveX, param.runSpeed, param.groundAcceleration, param.groundDeceleration, deltaTime);
		}


		void PlayerStateMachine::ApplyAirMove(const float deltaTime)
		{
			const PlayerParameter& param = GetParam();

			// 壁ジャンプの直後は、入力を受け付けずに蹴った勢いのまま進む
			if (IsWallJumpLocked())
			{
				return;
			}

			// ダッシュのまま空中に出たときは、同じ向きに入力している間、踏み切った時の速さで進む（ダッシュジャンプ）
			UpdateDashAir();
			if (IsDashAir())
			{
				ApplyHorizontalMove(static_cast<float>(m_dashAirDirection), m_dashAirSpeed, param.airAcceleration, param.airDeceleration, deltaTime);
				return;
			}
			ApplyHorizontalMove(GetCommand().moveX, param.runSpeed, param.airAcceleration, param.airDeceleration, deltaTime);
		}


		void PlayerStateMachine::ApplyStop(const float deltaTime)
		{
			const PlayerParameter& param = GetParam();
			ApplyHorizontalMove(0.0f, param.runSpeed, param.groundAcceleration, param.groundDeceleration, deltaTime);
		}


		void PlayerStateMachine::ApplyGrabMove(const float deltaTime)
		{
			const PlayerParameter& param = GetParam();
			ApplyHorizontalMove(GetCommand().moveX, param.grabMoveSpeed, param.groundAcceleration, param.groundDeceleration, deltaTime);
		}


		bool PlayerStateMachine::IsDashInputHeld() const
		{
			const CharacterCommand& command = GetCommand();
			if (!command.dashHold || !command.HasMoveInput())
			{
				return false;
			}
			const int direction = command.moveX > 0.0f ? 1 : -1;
			return direction == m_player->GetFacing();
		}


		void PlayerStateMachine::ApplyDashMove(const float runUpRate, const float deltaTime)
		{
			const PlayerParameter& param = GetParam();
			// スティックの倒し具合に関係なく、向いている方へ、走りとダッシュの間の速さで進む
			const float speed = math::Lerp(param.runSpeed, param.dashSpeed, math::Clamp01(runUpRate));
			ApplyHorizontalMove(static_cast<float>(m_player->GetFacing()), speed,
				param.groundAcceleration, param.groundDeceleration, deltaTime);
		}


		void PlayerStateMachine::StartDashAir()
		{
			const float speed = math::Abs(GetController().GetVelocity().x);
			// 走りより遅ければ、ダッシュの空中にしない（壁の前で跳んだときなど）
			if (speed <= GetParam().runSpeed)
			{
				m_dashAirSpeed = 0.0f;
				return;
			}
			m_dashAirSpeed = speed;
			m_dashAirDirection = m_player->GetFacing();
		}


		void PlayerStateMachine::UpdateDashAir()
		{
			if (!IsDashAir())
			{
				return;
			}
			const CharacterCommand& command = GetCommand();
			const bool isSameDirectionInput = command.HasMoveInput()
				&& (command.moveX > 0.0f ? 1 : -1) == m_dashAirDirection;
			// 入力をやめた・逆に入れた・壁に当たったら、ふつうの空中の動きに戻す
			if (!isSameDirectionInput || GetController().IsTouchingWall(m_dashAirDirection))
			{
				m_dashAirSpeed = 0.0f;
			}
		}


		bool PlayerStateMachine::CanWallSlide() const
		{
			const CharacterCommand& command = GetCommand();
			if (!command.HasMoveInput() || command.down)
			{
				return false;
			}
			const CharacterController& controller = GetController();
			if (controller.IsOnGround() || controller.GetVelocity().y > 0.0f)
			{
				return false;
			}
			// 体の上の方が壁にふさがれているときだけ（小さな段差や、てっぺんが頭より下の壁ではずり落ちない。崖つかまりにまかせる）
			const int direction = command.moveX > 0.0f ? 1 : -1;
			return controller.IsWallCoveringBody(direction, GetParam().wallSlideCoverFrom);
		}


		void PlayerStateMachine::StartWallJump()
		{
			const PlayerParameter& param = GetParam();
			CharacterController& controller = GetController();

			// ずり落ちている間は壁の方を向いているので、その逆へ跳ぶ
			const int jumpDirection = -m_player->GetFacing();
			m_player->SetFacing(jumpDirection);

			// ダッシュボタンを押していれば、ダッシュの速さで跳ぶ（ダッシュ壁ジャンプ）
			const bool isDashWallJump = param.isDashWallJumpEnabled && GetCommand().dashHold;
			const float speedX = isDashWallJump ? param.dashSpeed : param.wallJumpSpeedX;
			controller.SetVelocity(math::Vec2(speedX * static_cast<float>(jumpDirection), param.wallJumpVelocity));

			// ダッシュ壁ジャンプは、ダッシュジャンプと同じく、跳んだ向きに入力している間はダッシュの速さが続く
			// （走りより速くなければ StartDashAir の中で何もしない）
			if (isDashWallJump)
			{
				StartDashAir();
			}
			else
			{
				m_dashAirSpeed = 0.0f;
			}

			m_wallJumpLockTimer = param.wallJumpLockTime;
		}


		void PlayerStateMachine::Setup()
		{
			RegisterState(static_cast<int>(PlayerStateID::Idle), std::make_unique<PlayerIdleState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Run), std::make_unique<PlayerRunState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Crouch), std::make_unique<PlayerCrouchState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Jump), std::make_unique<PlayerJumpState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Fall), std::make_unique<PlayerFallState>(this));
			RegisterState(static_cast<int>(PlayerStateID::LedgeHang), std::make_unique<PlayerLedgeHangState>(this));
			RegisterState(static_cast<int>(PlayerStateID::ClimbUp), std::make_unique<PlayerClimbUpState>(this));
			RegisterState(static_cast<int>(PlayerStateID::HardLand), std::make_unique<PlayerHardLandState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Dead), std::make_unique<PlayerDeadState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Grab), std::make_unique<PlayerGrabState>(this));
			RegisterState(static_cast<int>(PlayerStateID::Dash), std::make_unique<PlayerDashState>(this));
			RegisterState(static_cast<int>(PlayerStateID::WallSlide), std::make_unique<PlayerWallSlideState>(this));

			m_airPeakY = GetController().GetPosition().y;
			ChangeState(PlayerStateID::Idle);
		}


		int PlayerStateMachine::CheckGlobalTransition()
		{
			// HPが0になったら、どのステートからでも死亡へ
			if (m_player->GetStatus()->IsDead())
			{
				return static_cast<int>(PlayerStateID::Dead);
			}
			return STATE_ID_NONE;
		}


		void PlayerStateMachine::PreUpdate(const float deltaTime)
		{
			const PlayerParameter& param = GetParam();
			CharacterController& controller = GetController();

			// しゃがみ以外で体が縮んだままなら元に戻す（空中でしゃがみが解除された時の保険）
			if (GetCurrentPlayerStateID() != PlayerStateID::Crouch && controller.GetHeight() < param.bodyHeight)
			{
				controller.TryResizeHeight(param.bodyHeight);
			}

			// ジャンプの先行入力
			if (GetCommand().jumpTrigger)
			{
				m_jumpBufferTimer = param.jumpBufferTime;
			}
			else if (m_jumpBufferTimer > 0.0f)
			{
				m_jumpBufferTimer -= deltaTime;
			}

			// コヨーテタイム（地面にいる間は満タンにしておき、離れたら減らす）
			// ジャンプした直後のフレームはまだ接地判定が残っているので、上昇中は満タンにしない
			if (controller.IsOnGround() && controller.GetVelocity().y <= 0.0f)
			{
				m_coyoteTimer = param.coyoteTime;
			}
			else if (m_coyoteTimer > 0.0f)
			{
				m_coyoteTimer -= deltaTime;
			}

			// 崖つかまりのクールダウン
			if (m_ledgeCooldownTimer > 0.0f)
			{
				m_ledgeCooldownTimer -= deltaTime;
			}

			// 壁ジャンプのあと、左右の入力を受け付けない時間
			if (m_wallJumpLockTimer > 0.0f)
			{
				m_wallJumpLockTimer -= deltaTime;
			}

			// ダッシュの空中・壁ジャンプの入力を受け付けない時間は、着地したら・崖につかまったら（重力OFF）終わり
			// ジャンプした直後のフレームはまだ接地判定が残っているので、上昇中は終わらせない（コヨーテタイムと同じ）
			if ((controller.IsOnGround() && controller.GetVelocity().y <= 0.0f) || !controller.IsGravityEnabled())
			{
				m_dashAirSpeed = 0.0f;
				m_wallJumpLockTimer = 0.0f;
			}

			// 落下距離の基準点：地面や崖（重力OFF）にいる間は今の高さ、空中では最高点を記録する
			// 壁をずり落ちている間も今の高さにする（ずり落ちて着地しても落下ダメージを受けない。壁から離れた所から数え直す）
			const float y = controller.GetPosition().y;
			const bool isWallSliding = GetCurrentPlayerStateID() == PlayerStateID::WallSlide;
			if (controller.IsOnGround() || !controller.IsGravityEnabled() || isWallSliding)
			{
				m_airPeakY = y;
			}
			else if (y > m_airPeakY)
			{
				m_airPeakY = y;
			}
		}


		PlayerStateMachine::PlayerStateMachine(Player* owner)
			: CharacterStateMachine(owner)
			, m_player(owner)
			, m_jumpBufferTimer(0.0f)
			, m_coyoteTimer(0.0f)
			, m_ledgeCooldownTimer(0.0f)
			, m_ledge()
			, m_airPeakY(0.0f)
			, m_dashAirSpeed(0.0f)
			, m_dashAirDirection(1)
			, m_wallJumpLockTimer(0.0f)
		{}
	}
}
