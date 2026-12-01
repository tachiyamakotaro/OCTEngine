/**
 * @file PlayerState.h
 * @brief プレイヤーの各ステート
 * @details 遷移図（主なもの）
 *
 *   Idle ⇄ Run          地上の移動
 *   Run → Dash          ダッシュボタンを押しながら走り続け、ダッシュの速さに届いた（助走）
 *   Dash → Run          ダッシュボタンを離した / 向いている方への入力をやめた
 *   Dash → Idle         壁にぶつかった
 *   Idle/Run/Dash → Crouch   下を押す（頭上が空けば立ち上がる）
 *   Idle/Run/Dash → Jump     ジャンプ（先行入力あり。Dash からはダッシュジャンプ）
 *   Idle/Run/Dash → Fall     足場がなくなった（コヨーテタイム中はまだジャンプできる）
 *   Jump → Fall         上昇が終わった / 天井に頭をぶつけた
 *   Jump/Fall → LedgeHang  向いている方向に崖があった
 *   LedgeHang → ClimbUp    上 or ジャンプ
 *   LedgeHang → Fall       下 / つかむボタンを離した（自動つかまりOFF時）
 *   ClimbUp → Idle         登りきった
 *   Fall → Idle/Run        普通に着地
 *   Fall → Dash            ダッシュジャンプのまま、ダッシュボタンと入力を続けて着地
 *   Fall → HardLand        高いところから着地（ダメージ／死亡）
 *   Fall → WallSlide       落ちている間に、壁に向かって左右を入力した（壁をずり落ちる）
 *   WallSlide → Jump       ジャンプ（先行入力あり）→ 壁と逆の方向へ跳ぶ（壁ジャンプ。ジャンプのステートを使いまわす）
 *   WallSlide → Fall       壁に向かう入力をやめた / 下を押した / 壁がなくなった
 *   WallSlide → Idle/Run   着地（ずり落ちている間は落下距離を数えないので、落下ダメージはない）
 *   Idle/Run → Grab     鏡・日よけ板をつかんだ / 鏡を回した
 *   Grab → Idle/Run     手を離した / 回し終わった
 *   Grab → Fall         足場がなくなった
 *   どこからでも → Dead      HPが0（PlayerStateMachine::CheckGlobalTransition）
 */
#pragma once
#include "Source/Actor/Character/ICharacterState.h"
#include "PlayerStateMachine.h"


namespace app
{
	namespace actor
	{
		struct PlayerParameter;
		struct CharacterCommand;


		/**
		 * @brief プレイヤーのステートの基底クラス（よく使うものへの近道を用意する）
		 */
		class PlayerStateBase : public ICharacterState
		{
		public:
			explicit PlayerStateBase(PlayerStateMachine* machine) : m_machine(machine) {}
			~PlayerStateBase() override = default;


		protected:
			/** ステートIDを int にする */
			static int ToID(const PlayerStateID id) { return static_cast<int>(id); }

			Player& GetPlayer() const { return m_machine->GetPlayer(); }
			CharacterController& GetController() const { return m_machine->GetController(); }
			const CharacterCommand& GetCommand() const { return m_machine->GetCommand(); }
			const PlayerParameter& GetParam() const { return m_machine->GetParam(); }
			float GetStateTime() const { return m_machine->GetStateTime(); }
			/** アニメーション再生 */
			void PlayAnimation(int animation) const;
			/**
			 * @brief アニメーション再生（前のアニメーションから混ぜ変える時間を指定する）
			 * @param interpolateTime 前のアニメーションから混ぜ変える時間（秒。エンジンの補間は 1 秒まで）
			 */
			void PlayAnimation(int animation, float interpolateTime) const;
			/** 地上で、ジャンプ/しゃがみ/落下 のどれかに移るか（Idle と Run で共通） */
			int CheckGroundCommonTransition() const;


		protected:
			/** ステートマシン */
			PlayerStateMachine* m_machine;
		};




		/************************************/


		/** 立ち */
		class PlayerIdleState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Idle"; }
		};


		/** 走り（ダッシュボタンを押しながら走り続けると、助走がたまってダッシュになる） */
		class PlayerRunState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Run"; }

		private:
			/**
			 * @brief 助走がどこまで進んだか（0 = 走りの速さ 〜 1 = ダッシュの速さ）
			 * @details 最初は大きく、1 に近づくほどゆっくり増える（徐々に最高速に近づく）
			 */
			float GetRunUpRate() const;

			/** ダッシュボタンを押しながら走り続けた時間（助走） */
			float m_dashRunUpTimer = 0.0f;
		};


		/**
		 * @brief ダッシュ
		 * @details ・助走でダッシュの速さに届いてから入る。入ったあとはダッシュの速さのまま進む
		 *          ・ダッシュボタンを離す / 向いている方への入力をやめると走りに戻る
		 *          ・ここからジャンプするとダッシュジャンプ（PlayerStateMachine::StartDashAir）
		 */
		class PlayerDashState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Dash"; }
		};


		/** しゃがみ */
		class PlayerCrouchState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			void Exit() override;
			int CheckTransition() override;
			const char* GetName() const override { return "Crouch"; }
		};


		/**
		 * @brief ジャンプ（上昇中）
		 * @details 1つ前のステートで跳び方が変わる
		 *          ・Dash      … ダッシュジャンプ（PlayerStateMachine::StartDashAir）
		 *          ・WallSlide … 壁ジャンプ（PlayerStateMachine::StartWallJump）
		 */
		class PlayerJumpState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Jump"; }

		private:
			/** 小ジャンプの減速を済ませたか */
			bool m_isJumpCut = false;
		};


		/** 落下中 */
		class PlayerFallState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Fall"; }
		};


		/**
		 * @brief 壁をずり落ちる（マリオ）
		 * @details ・落ちている間に、壁に向かって左右を入力すると入る。壁の方を向いたまま、wallSlideSpeed でゆっくり落ちる
		 *          ・ここでジャンプすると、ジャンプのステートで壁と逆の方向へ跳ぶ（壁ジャンプ）
		 *          ・ずり落ちている間は落下距離を数えない（PlayerStateMachine::PreUpdate）
		 */
		class PlayerWallSlideState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "WallSlide"; }
		};


		/** 崖にぶら下がり */
		class PlayerLedgeHangState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			void Exit() override;
			int CheckTransition() override;
			const char* GetName() const override { return "LedgeHang"; }
		};


		/** 崖を登る */
		class PlayerClimbUpState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			void Exit() override;
			int CheckTransition() override;
			const char* GetName() const override { return "ClimbUp"; }

		private:
			/**
			 * @brief モデルを、ぶら下がった位置に置いたまま描くようにする（見た目だけ）
			 * @param carried 登り始めてから動く床に運ばれた分
			 */
			void UpdateClimbModel(const math::Vec2& carried) const;

		private:
			/** 登り始めの位置 */
			math::Vec2 m_startPosition;
			/** 登りきった位置 */
			math::Vec2 m_endPosition;
		};


		/** 高いところから落ちてよろける */
		class PlayerHardLandState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "HardLand"; }
		};


		/**
		 * @brief 物（鏡・日よけ板）をつかんで動かす / 鏡を回す
		 * @details 物を動かすのは MirrorInteractor / ShadeInteractor。ここでは見た目と動きの速さだけを決める。
		 *          ・つかんでいる間は物の方を向いたまま（引くときに後ろを向かない）、ゆっくり動く
		 *          ・止まっていれば GrabIdle、物の方へ進めば Push、離れれば Pull
		 *          ・鏡を回したときは、少しの間その場で Push
		 */
		class PlayerGrabState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			int CheckTransition() override;
			const char* GetName() const override { return "Grab"; }

		private:
			/** 動き方に合わせてアニメーションを選ぶ */
			void UpdateAnimation() const;
		};


		/** 死亡 */
		class PlayerDeadState : public PlayerStateBase
		{
		public:
			using PlayerStateBase::PlayerStateBase;
			void Enter() override;
			void Update(float deltaTime) override;
			const char* GetName() const override { return "Dead"; }
		};
	}
}
