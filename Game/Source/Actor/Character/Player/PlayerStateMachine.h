/**
 * @file PlayerStateMachine.h
 * @brief プレイヤーのステートマシン
 * @details ステートの登録と、複数のステートで使う共通処理を持つ。
 *          ・ジャンプの先行入力 / コヨーテタイム
 *          ・崖つかまりの判定と、つかんだ崖の情報
 *          ・落下距離（落下ダメージ用）
 *          ・地上/空中の左右移動
 *          ・壁ジャンプのあと、少しの間左右の入力を受け付けない時間
 */
#pragma once
#include "Source/Actor/Character/CharacterController.h"
#include "Source/Actor/Character/CharacterStateMachine.h"


namespace app
{
	namespace actor
	{
		class Player;
		struct PlayerParameter;
		struct CharacterCommand;


		/**
		 * @brief プレイヤーのステートID
		 */
		enum class PlayerStateID : int
		{
			Idle,		//!< 立ち
			Run,		//!< 走り
			Crouch,		//!< しゃがみ
			Jump,		//!< ジャンプ（上昇中）
			Fall,		//!< 落下中
			LedgeHang,	//!< 崖にぶら下がり
			ClimbUp,	//!< 崖を登る
			HardLand,	//!< 高いところから落ちてよろける
			Dead,		//!< 死亡
			Grab,		//!< 物（鏡・日よけ板）をつかんで動かす / 鏡を回す
			Dash,		//!< ダッシュ
			WallSlide,	//!< 壁をずり落ちる（ここでジャンプすると壁ジャンプ）
			Num
		};


		/**
		 * @brief プレイヤーのステートマシン
		 */
		class PlayerStateMachine : public CharacterStateMachine
		{
		public:
			// ---- 便利な取得関数（ステートから使う）----
			Player& GetPlayer() const;
			const PlayerParameter& GetParam() const;
			const CharacterCommand& GetCommand() const;
			CharacterController& GetController() const;
			/**
			 * @brief PlayerStateID で切り替える
			 */
			void ChangeState(PlayerStateID stateID);
			using CharacterStateMachine::ChangeState;
			/**
			 * @brief 現在のステートIDを PlayerStateID で取得
			 */
			PlayerStateID GetCurrentPlayerStateID() const;


		public:
			// ---- ジャンプ ----
			/** @brief ジャンプの先行入力が残っているか */
			inline bool IsJumpBuffered() const { return m_jumpBufferTimer > 0.0f; }
			/** @brief 足場から落ちた直後のジャンプ猶予が残っているか */
			inline bool CanCoyoteJump() const { return m_coyoteTimer > 0.0f; }
			/** @brief ジャンプを使った（先行入力とコヨーテタイムを消費する） */
			void ConsumeJump();

			// ---- 崖つかまり ----
			/**
			 * @brief 今崖をつかもうとしているか（クールダウン・入力を見る）
			 */
			bool WantsToGrabLedge() const;
			/**
			 * @brief 向いている方向につかまれる崖があれば記録して true を返す
			 */
			bool TryFindLedge();
			/** @brief 最後に見つけた崖 */
			inline const LedgeInfo& GetLedge() const { return m_ledge; }
			/** @brief 崖から手を離した（しばらく再びつかまない） */
			void StartLedgeCooldown();

			// ---- 落下距離 ----
			/**
			 * @brief 最後に地面（または崖）にいた時の最高点から、今の位置までの落下距離
			 */
			float GetFallDistance() const;

			// ---- 移動 ----
			/** @brief 入力に合わせて向きを変える */
			void UpdateFacingFromInput();
			/** @brief 地上の左右移動 */
			void ApplyGroundMove(float deltaTime);
			/** @brief 空中の左右移動 */
			void ApplyAirMove(float deltaTime);
			/** @brief 左右の速度を止める方向に減速する */
			void ApplyStop(float deltaTime);
			/** @brief 物をつかんで引きずっているときの左右移動（ゆっくり） */
			void ApplyGrabMove(float deltaTime);

			// ---- ダッシュ ----
			/**
			 * @brief ダッシュボタンを押しながら、向いている方へ入力しているか
			 */
			bool IsDashInputHeld() const;
			/**
			 * @brief 地上のダッシュ（助走中も含む）の左右移動
			 * @param runUpRate 助走がどこまで進んだか（0 = 走りの速さ 〜 1 = ダッシュの速さ）
			 */
			void ApplyDashMove(float runUpRate, float deltaTime);
			/**
			 * @brief ダッシュのまま空中に出た（ダッシュジャンプ / ダッシュで足場から落ちた）
			 * @details 今の左右の速さを覚えておき、同じ向きに入力している間は空中でもその速さで進む
			 */
			void StartDashAir();
			/** @brief ダッシュのまま空中にいるか（着地・入力をやめる・壁に当たると終わる） */
			inline bool IsDashAir() const { return m_dashAirSpeed > 0.0f; }

			// ---- 壁ずり落ち・壁ジャンプ ----
			/**
			 * @brief 壁をずり落ち始められるか
			 * @details 落ちている（上昇中ではない）・地面にいない・壁に向かって左右を入力している・その向きの壁に触れている
			 *          （下を押している間はずり落ちない：わざと落ちたいとき用）
			 */
			bool CanWallSlide() const;
			/**
			 * @brief 壁ジャンプする（壁と逆の方向へ跳ぶ）
			 * @details 今向いている方（ずり落ちている壁）と逆を向き、壁から離れる速さと上向きの速さを入れる。
			 *          少しの間左右の入力を受け付けないので、壁に向かって倒したままでも壁から離れられる。
			 *          ダッシュボタンを押していれば、ダッシュの速さで跳んでダッシュの空中にする（ダッシュ壁ジャンプ）
			 */
			void StartWallJump();
			/** @brief 壁ジャンプのあとの、左右の入力を受け付けない時間の途中か */
			inline bool IsWallJumpLocked() const { return m_wallJumpLockTimer > 0.0f; }


		public:
			void Setup() override;


		protected:
			int CheckGlobalTransition() override;
			void PreUpdate(float deltaTime) override;


		private:
			/**
			 * @brief ダッシュのまま空中にいられなくなったら終わらせる（向きの違う入力・入力なし・壁に当たった）
			 */
			void UpdateDashAir();


		public:
			explicit PlayerStateMachine(Player* owner);
			~PlayerStateMachine() override = default;


		private:
			/** 持ち主のプレイヤー */
			Player* m_player;
			/** ジャンプ先行入力の残り時間 */
			float m_jumpBufferTimer;
			/** コヨーテタイムの残り時間 */
			float m_coyoteTimer;
			/** 崖を再びつかめるまでの残り時間 */
			float m_ledgeCooldownTimer;
			/** 最後に見つけた崖 */
			LedgeInfo m_ledge;
			/** 空中にいる間の最高点（落下距離の計算用） */
			float m_airPeakY;
			/** ダッシュのまま空中に出たときの左右の速さ（0 ならダッシュの空中ではない） */
			float m_dashAirSpeed;
			/** ダッシュのまま空中に出たときの向き（右 1 / 左 -1） */
			int m_dashAirDirection;
			/** 壁ジャンプのあと、左右の入力を受け付けない残り時間 */
			float m_wallJumpLockTimer;
		};
	}
}
