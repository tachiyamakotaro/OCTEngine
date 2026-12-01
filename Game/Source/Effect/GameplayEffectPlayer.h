/**
 * @file GameplayEffectPlayer.h
 * @brief インゲームのエフェクト（プレイヤーの動きの土ぼこり）を出す
 * @details SE（GameplaySEPlayer）と同じ考え方：プレイヤーのクラスにはエフェクトのことを書かず、
 *          毎フレーム「前のフレームからステートがどう変わったか」を見て出す。
 *          （Player・ステートマシンは、エフェクトのことを知らないまま）
 *
 *          出すもの
 *          ・ダッシュになった瞬間（Run → Dash）：足元から後ろへ、土ぼこりがぶわっと広がる
 *          ・ダッシュ中（Dash の間）            ：足元の少し後ろに、小さな煙を一定の間隔で出し続ける
 *          ・壁ジャンプ（WallSlide → Jump）     ：蹴った所から、土ぼこりが壁に沿って飛び散る
 *          煙1つ1つは MovingEffect。動き方はダッシュと壁ジャンプで別々（dashDustMotion / wallKickDustMotion）。
 *          ダッシュの煙は出た所から外へ広がりながら上がり、少しずつ大きくなる。壁ジャンプの煙はその場で出るだけ。
 *          煙の並べ方（形）は GameplayEffectPlayer.cpp の DASH_DUST / DASH_TRAIL_DUST / WALL_KICK_DUST の表。
 *
 *          使い方（DebugScene）… GameplaySEPlayer と同じ所で呼ぶ
 *          ・Start とリスタートのあとに Reset（今の状態を覚えるだけで、エフェクトは出さない）
 *          ・毎フレーム、プレイヤーの更新が終わったあとに Update
 *          調整はデバッグウィンドウの「Effect」（GameplayEffectEditor）。
 */
#pragma once


namespace app
{
	namespace actor
	{
		class Player;
	}


	namespace effect
	{
		/**
		 * @brief 煙1つの形（基準の位置からのずれと、大きさの割合）
		 * @details 煙をいくつか並べるときの表に使う（GameplayEffectPlayer.cpp の DASH_DUST など）
		 */
		struct PuffShape
		{
			/** 決めた向き（ダッシュなら後ろ、壁ジャンプなら壁から離れる方）へのずれ */
			float forward;
			/** 上へのずれ */
			float up;
			/** 奥へのずれ（重なって1つに見えないように、少しずつ前後にずらす） */
			float depth;
			/** 大きさの割合（基準の大きさに掛ける） */
			float scaleRate;
		};


		/**
		 * @brief 煙の動き方の調整値（MovingEffect に渡す動き方の、もとになる値）
		 * @details 煙は、出た所（基準の位置）から外へ spreadSpeed で広がり、決めた向き（ダッシュなら後ろ）へ driftSpeed で流れ、
		 *          riseSpeed で上がり、だんだん止まりながら growTime 秒で growScaleRate 倍の大きさになる。
		 *          広がらない・大きくならない煙にしたいときは、spreadSpeed・driftSpeed・riseSpeed を 0、growScaleRate を 1 にする
		 * @note 値は { spreadSpeed, riseSpeed, slowDown, growScaleRate, growTime, driftSpeed, floatSpeed } の順で書く
		 */
		struct DustMotionSetting
		{
			/** 煙が広がる速さ（出た所から外へ） */
			float spreadSpeed = 0.0f;
			/** 煙が上がる速さ */
			float riseSpeed = 0.0f;
			/** 煙の速さの落ち方（1 秒あたり。大きいほどすぐ止まる。広がる距離はおよそ 速さ ÷ この値） */
			float slowDown = 3.0f;
			/** 煙が最後に何倍の大きさになるか（1 で変わらない） */
			float growScaleRate = 1.0f;
			/** 煙が大きくなるのにかける時間（秒） */
			float growTime = 0.6f;
			/**
			 * @brief 決めた向き（PuffShape::forward の向き。ダッシュなら後ろ）へ流れる速さ
			 * @details spreadSpeed（出た所から外へ）と違い、煙の位置に関係なく、みんな同じ向きへ流れる（後ろになびく）
			 */
			float driftSpeed = 0.0f;
			/**
			 * @brief ゆっくり立ち昇り続ける速さ（ほかの速さと違って止まらない。煙が消えるまで上がり続ける）
			 * @details 煙は約 2 秒で消えるので、上がる高さはおよそ この値 × 2
			 */
			float floatSpeed = 0.0f;
		};


		/**
		 * @brief インゲームのエフェクトを出す
		 */
		class GameplayEffectPlayer
		{
		public:
			// ---- 調整値（デバッグウィンドウの Effect で変えられる）----
			/** エフェクトを出すか */
			bool isEnabled = true;

			// 土ぼこりの大きさ（煙は Mist.efk で、大きさ 1 だと幅 10 ほど。0 で出さない）
			/** ダッシュになった瞬間の土ぼこりの大きさ */
			float dashDustScale = 6.0f;
			/** ダッシュ中に出し続ける小さな煙の大きさ */
			float dashTrailDustScale = 2.5f;
			/** ダッシュ中に小さな煙を出す間隔（秒） */
			float dashTrailDustInterval = 0.08f;
			/** 壁ジャンプの土ぼこりの大きさ */
			float wallKickDustScale = 5.0f;
			/** 壁ジャンプの土ぼこりを出す高さ（足元から。蹴った足のあたり） */
			float wallKickDustHeight = 25.0f;

			// 煙の動き
			/** ダッシュになった瞬間の煙：横と上へ広がりながら大きくなる（見やすくするため） */
			DustMotionSetting dashDustMotion = { 150.0f, 90.0f, 3.0f, 1.8f, 0.6f };
			/** ダッシュ中の小さな煙：後ろへなびきながら、少しずつ立ち昇る（ぱっと上がりすぎないように） */
			DustMotionSetting dashTrailDustMotion = { 0.0f, 20.0f, 2.5f, 1.6f, 0.6f, 160.0f, 15.0f };
			/** 壁ジャンプの煙：その場で出るだけ（広がらない・大きくならない。広げると散らかって見えるため） */
			DustMotionSetting wallKickDustMotion = { 0.0f, 0.0f, 3.0f, 1.0f, 0.6f };

		public:
			/**
			 * @brief 今の状態を覚え直す（エフェクトは出さない）。使うエフェクトも読み込んでおく
			 * @details Start のあと・リスタートのあとに呼ぶ
			 */
			void Reset(const actor::Player& player);
			/**
			 * @brief 前のフレームからの変化を見てエフェクトを出す（毎フレーム）
			 * @param deltaTime 経過時間
			 * @param player プレイヤー（Update が終わったもの）
			 */
			void Update(float deltaTime, const actor::Player& player);

		public:
			// ---- 確認用 ----
			/** @brief 出した煙の数 */
			inline int GetPuffCount() const { return m_puffCount; }

		public:
			GameplayEffectPlayer();
			~GameplayEffectPlayer() = default;
			GameplayEffectPlayer(const GameplayEffectPlayer&) = delete;
			GameplayEffectPlayer& operator=(const GameplayEffectPlayer&) = delete;

		private:
			/** ステートが変わった瞬間のエフェクト */
			void OnPlayerStateChanged(int prevStateID, int stateID, const actor::Player& player);
			/** ダッシュ中の小さな煙（一定の間隔） */
			void UpdateDashTrail(float deltaTime, const actor::Player& player);

			/** ダッシュになった瞬間：足元から後ろへ、土ぼこりがぶわっと広がる */
			void PlayDashDust(const actor::Player& player);
			/** ダッシュ中：足元の少し後ろに、小さな煙を1つ出す（出すたびに形の表の次の形にする） */
			void PlayDashTrailDust(const actor::Player& player);
			/** 壁ジャンプ：蹴った所から、土ぼこりが壁に沿って飛び散る */
			void PlayWallKickDust(const actor::Player& player);

			/**
			 * @brief 煙を1つ、形のとおりにずらして出す
			 * @param origin 基準の位置
			 * @param direction 形の forward の向き（右 1 / 左 -1）
			 * @param baseScale 基準の大きさ
			 * @param motion 動き方（広がる・上がる・大きくなる）
			 */
			void PlayPuff(const Vector3& origin, int direction, float baseScale, const PuffShape& shape, const DustMotionSetting& motion);

		private:
			/** 前のフレームのステート（PlayerStateID。まだ覚えていなければ -1） */
			int m_prevStateID;
			/** 次にダッシュ中の小さな煙を出すまでの時間 */
			float m_trailDustTimer;
			/** ダッシュ中の小さな煙を出した数（次に使う形を決める） */
			int m_trailDustCount;
			/** 出した煙の数（確認用） */
			int m_puffCount;
		};
	}
}
