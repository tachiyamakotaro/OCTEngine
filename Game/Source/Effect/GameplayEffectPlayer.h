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
 *          煙1つ1つは MovingEffect で、出た所から外へ広がりながら上がり、少しずつ大きくなる。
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

			// 煙の動き（MovingEffect。上の煙すべて）
			/** 煙が広がる速さ（出た所から外へ。壁ジャンプでは壁に沿って上下にも広がる） */
			float dustSpreadSpeed = 150.0f;
			/** 煙が上がる速さ */
			float dustRiseSpeed = 90.0f;
			/** 煙の速さの落ち方（1 秒あたり。大きいほどすぐ止まる。広がる距離はおよそ 速さ ÷ この値） */
			float dustSlowDown = 3.0f;
			/** 煙が最後に何倍の大きさになるか */
			float dustGrowScaleRate = 1.8f;
			/** 煙が大きくなるのにかける時間（秒） */
			float dustGrowTime = 0.6f;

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
			 * @brief 煙を1つ、形のとおりにずらして出す（出た所から外へ広がりながら上がる）
			 * @param origin 基準の位置
			 * @param direction 形の forward の向き（右 1 / 左 -1）
			 * @param baseScale 基準の大きさ
			 */
			void PlayPuff(const Vector3& origin, int direction, float baseScale, const PuffShape& shape);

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
