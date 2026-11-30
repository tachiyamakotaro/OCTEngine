/**
 * @file HoldRepeater.h
 * @brief 押しっぱなし（長押し）を判定して、押しているあいだ「くり返し」の合図を出す汎用クラス
 * @details 押した瞬間に1回。そのまま押し続けると、少し待ってから（firstDelay）くり返し始め、
 *          くり返しの間隔は startInterval から minInterval まで、accelerateTime 秒かけてだんだん短くなる（だんだん速くなる）。
 *
 *          時間（押した瞬間を 0）の例（今の設定）
 *            0.00 … 1回目（押した瞬間）
 *            0.40 … 2回目（firstDelay）
 *            0.62 … 3回目（間隔 0.22 から）
 *            …    … だんだん間隔が短くなり、押してから約 1.9 秒で 0.06 秒ごと（1秒に約 16 回）
 *
 *          TKey は「何を押しているか」を表す型（方向の enum、ボタンの enum、番号など。== で比べられる物）。
 *          押している物が変わったら（左 → 右など）、変わった瞬間を「押した瞬間」として数え直す。
 *          入力のしかた（パッド・キーボード・スティック）は知らない。呼ぶ側が「今押している物」を渡す。
 *          IsRepeating で、今の合図が「押した瞬間」か「押し続けてのくり返し」かが分かる。
 *          WaitForRelease を呼ぶと、くり返しを止めて、一度はなすまで反応しない（端で止めたいときなど）。
 *          UI だけでなく、ゲームの中（InputAction の長押しなど）でも使えるように Input フォルダに置いている。
 *
 *          使い方（メニューの左右の例）
 *              input::HoldRepeater<ui::MenuDirection> repeater(setting);
 *              repeater.Reset();                                          // 開いたとき
 *              if (const auto key = repeater.Update(menuInput.GetHeldHorizontal(), deltaTime))  // 毎フレーム
 *              {
 *                  // *key の方向へ1つ動かす
 *              }
 */
#pragma once
#include <optional>


namespace app
{
	namespace input
	{
		/**
		 * @brief 長押しのくり返しの速さ
		 */
		struct HoldRepeatSetting
		{
			/** 押した瞬間から、くり返しが始まるまで（秒） */
			float firstDelay = 0.4f;
			/** くり返し始めの間隔（秒） */
			float startInterval = 0.22f;
			/** 一番速くなったときの間隔（秒） */
			float minInterval = 0.06f;
			/** くり返し始めてから、一番速くなるまで（秒） */
			float accelerateTime = 1.5f;
		};


		/**
		 * @brief 長押しのくり返し
		 * @tparam TKey 何を押しているかを表す型（== で比べられる物）
		 */
		template<typename TKey>
		class HoldRepeater
		{
		public:
			explicit HoldRepeater(const HoldRepeatSetting& setting = HoldRepeatSetting())
				: m_setting(setting)
				, m_heldKey()
				, m_holdTime(0.0f)
				, m_nextRepeatTime(0.0f)
				, m_isWaitingRelease(true)
			{}

			/**
			 * @brief はじめからにする（メニューを開いたときなど）
			 * @details 今押したままの物には、一度はなすまで反応しない（開いた瞬間に勝手に動かないように）
			 */
			void Reset()
			{
				m_heldKey.reset();
				m_holdTime = 0.0f;
				m_nextRepeatTime = 0.0f;
				m_isWaitingRelease = true;
			}

			/**
			 * @brief くり返しを止めて、一度はなすまで反応しない（押し直すと、また押した瞬間から始まる）
			 * @details 例：メニューの端まで来たら止めて、押し直したときだけ反対側へ回り込ませたいとき
			 */
			void WaitForRelease()
			{
				Reset();
			}

			/**
			 * @brief 今の合図が「押し続けてのくり返し」か（false なら押した瞬間。Update が押している物を返したあとに見る）
			 */
			bool IsRepeating() const
			{
				return m_heldKey.has_value() && m_holdTime > 0.0f;
			}

			/**
			 * @brief 時間を進めて、今フレーム「1回分動かす」かを返す（毎フレーム1回呼ぶ）
			 * @param heldKey 今押している物（何も押していなければ std::nullopt）
			 * @param deltaTime 前のフレームからの時間（秒）
			 * @return 今フレーム動かすなら押している物、動かさないなら std::nullopt
			 */
			std::optional<TKey> Update(const std::optional<TKey>& heldKey, const float deltaTime)
			{
				// Reset のあとは、一度はなすまで待つ
				if (m_isWaitingRelease)
				{
					if (!heldKey.has_value())
					{
						m_isWaitingRelease = false;
					}
					return std::nullopt;
				}

				// 押し始めた・押している物が変わった・はなした
				if (heldKey != m_heldKey)
				{
					m_heldKey = heldKey;
					m_holdTime = 0.0f;
					m_nextRepeatTime = m_setting.firstDelay;
					// 押した瞬間に1回（はなしたときは heldKey が空なので、何もしない）
					return heldKey;
				}
				if (!heldKey.has_value())
				{
					return std::nullopt;
				}

				// 押し続けている：次のくり返しの時間になったら1回
				m_holdTime += deltaTime;
				if (m_holdTime < m_nextRepeatTime)
				{
					return std::nullopt;
				}
				// 1フレームに何回も動かないように、今の時間から次の間隔を数える
				m_nextRepeatTime = m_holdTime + GetInterval();
				return heldKey;
			}


		private:
			/** 今のくり返しの間隔（くり返し始めてからの時間で、だんだん短くなる） */
			float GetInterval() const
			{
				const float repeatTime = m_holdTime - m_setting.firstDelay;
				const float accelerateTime = m_setting.accelerateTime > 0.0f ? m_setting.accelerateTime : 1.0f;
				float rate = repeatTime / accelerateTime;
				rate = rate < 0.0f ? 0.0f : (rate > 1.0f ? 1.0f : rate);
				return m_setting.startInterval + (m_setting.minInterval - m_setting.startInterval) * rate;
			}


		private:
			/** 速さの設定 */
			HoldRepeatSetting m_setting;
			/** 押している物（押していなければ空） */
			std::optional<TKey> m_heldKey;
			/** 押し始めてからの時間（秒） */
			float m_holdTime;
			/** 次にくり返す時間（押し始めてからの秒） */
			float m_nextRepeatTime;
			/** Reset のあと、一度はなすのを待っているか */
			bool m_isWaitingRelease;
		};
	}
}
