/**
 * @file InputSnapshot.h
 * @brief 1フレームぶんの入力の写し（InputSnapshot）と、その写しを返す入力デバイス（SnapshotInputDevice）
 * @details ・InputSnapshot … 「このフレームに、どのアクションを押していて、左右の入力はいくつだったか」だけを持つ値。
 *                            どの入力デバイスからでも Capture で作れる（パッド・キーボードなどを知らなくてよい）
 *          ・SnapshotInputDevice … 渡された写しをそのまま返す IInputDevice。
 *                            PlayerController はこれを読むだけなので、写しの中身が
 *                            「今のパッドの入力」でも「リプレイの記録」でも、同じように動く。
 *
 *          使い方（毎フレーム）
 *              m_frameInput.SetSnapshot(input::InputSnapshot::Capture(m_gamePad));  // ふつうに遊ぶとき
 *              m_frameInput.SetSnapshot(記録したフレームの入力);                    // リプレイのとき
 *
 *          リプレイ以外（自動テスト・デモの自動操作など）でも使えるように、Input フォルダに置いている。
 */
#pragma once
#include "IInputDevice.h"
#include <cstdint>


namespace app
{
	namespace input
	{
		/**
		 * @brief 1フレームぶんの入力の写し
		 */
		class InputSnapshot
		{
		public:
			/** 押しているアクションの印（InputAction の番号のビット） */
			using PressedBits = uint16_t;


		public:
			/**
			 * @brief 入力デバイスの今の入力を写す
			 */
			static InputSnapshot Capture(const IInputDevice& device);


		public:
			/** 何も押していない */
			InputSnapshot();
			/**
			 * @param moveX 左右の入力（-1.0〜1.0）
			 * @param pressedBits 押しているアクションの印（ファイルから戻すとき用）
			 */
			InputSnapshot(float moveX, PressedBits pressedBits);


		public:
			/** アクションを押しているか */
			bool IsPress(InputAction action) const;
			/** 左右の入力（-1.0〜1.0） */
			float GetMoveX() const { return m_moveX; }
			/** 押しているアクションの印（ファイルに書くとき用） */
			PressedBits GetPressedBits() const { return m_pressedBits; }


		private:
			/** アクションの印（ビット） */
			static PressedBits ToBit(InputAction action);


		private:
			/** 左右の入力 */
			float m_moveX;
			/** 押しているアクションの印 */
			PressedBits m_pressedBits;
		};


		/**
		 * @brief 渡された入力の写しを返す入力デバイス
		 */
		class SnapshotInputDevice : public IInputDevice
		{
		public:
			/** このフレームの入力を決める（PlayerController が読む前に呼ぶ） */
			void SetSnapshot(const InputSnapshot& snapshot) { m_snapshot = snapshot; }


		public:
			bool IsPress(InputAction action) const override { return m_snapshot.IsPress(action); }
			float GetMoveX() const override { return m_snapshot.GetMoveX(); }


		private:
			/** このフレームの入力 */
			InputSnapshot m_snapshot;
		};
	}
}
