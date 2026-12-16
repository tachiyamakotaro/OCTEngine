/**
 * @file InputSnapshot.cpp
 * @brief 1フレームぶんの入力の写し
 */
#include "stdafx.h"
#include "InputSnapshot.h"


namespace app
{
	namespace input
	{
		static_assert(static_cast<int>(InputAction::Num) <= 16, "InputAction が 16 個より多いと PressedBits に入りません（uint32_t にしてください）");


		InputSnapshot InputSnapshot::Capture(const IInputDevice& device)
		{
			PressedBits bits = 0;
			for (int i = 0; i < static_cast<int>(InputAction::Num); ++i)
			{
				const InputAction action = static_cast<InputAction>(i);
				if (device.IsPress(action))
				{
					bits |= ToBit(action);
				}
			}
			return InputSnapshot(device.GetMoveX(), bits);
		}


		InputSnapshot::InputSnapshot()
			: m_moveX(0.0f)
			, m_pressedBits(0)
		{}


		InputSnapshot::InputSnapshot(const float moveX, const PressedBits pressedBits)
			: m_moveX(moveX)
			, m_pressedBits(pressedBits)
		{}


		bool InputSnapshot::IsPress(const InputAction action) const
		{
			return (m_pressedBits & ToBit(action)) != 0;
		}


		InputSnapshot::PressedBits InputSnapshot::ToBit(const InputAction action)
		{
			return static_cast<PressedBits>(1u << static_cast<unsigned int>(action));
		}
	}
}
