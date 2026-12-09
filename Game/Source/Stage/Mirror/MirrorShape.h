#pragma once
#include "Source/Core/Math/MathUtil.h"
#include <cmath>


/**
 * @file MirrorShape.h
 * @brief 反射鏡のモデルの形（厚さ・奥行き）と、鏡の面をカメラに向ける傾き
 */
namespace app
{
	namespace stage
	{
		/**
		 * @brief 反射鏡のモデルの形
		 * @details ・鏡のモデル（GimmickRenderer）と鏡の縁取り（MirrorOutlineRenderer）の両方がこれを使うので、形と傾きがずれない
		 *          ・鏡の面はモデルの +Y の面。カメラは少し上から見ているので、そのままだと
		 *            面が上を向いたときだけ見えて、下を向くとまったく見えなくなる。
		 *            そこで、鏡を長さの軸（モデルの X 軸）のまわりに回して、面を手前（カメラ側）に向ける。
		 *            どの向きに回しても、面がカメラのほうを向く
		 *          ・傾ける角度は、面の向きで変える。カメラが見下ろしている分、上向きの面は少し傾けるだけで見え、
		 *            下向きの面は大きく傾けないと見えない。上向きは faceTiltUpDeg、下向きは faceTiltDownDeg、
		 *            横向きはその間（面の向きに合わせてなめらかに変わる）。こうすると、どの向きでも見え方がそろう
		 *          ・見た目だけの傾き。光の反射の計算（LightMirror）は変わらない
		 */
		struct MirrorShape
		{
			/** 板の厚さ */
			float thickness = 10.0f;
			/** 奥行き（Z 方向の長さ） */
			float depth = 80.0f;
			/** 鏡の面が上を向いているときに、面を手前に向ける角度（度。カメラが見下ろしているので小さめでよい） */
			float faceTiltUpDeg = 3.0f;
			/** 鏡の面が下を向いているときに、面を手前に向ける角度（度。カメラから見えにくいので大きめにする） */
			float faceTiltDownDeg = 22.0f;

			/**
			 * @brief 鏡の傾きが angleDeg のときに、面を手前に向ける角度（度）
			 * @details 面が真上なら faceTiltUpDeg、真下なら faceTiltDownDeg、真横ならその真ん中
			 */
			float CalcFaceTiltDeg(const float angleDeg) const
			{
				// 面の向きの上下の成分（1 = 真上、0 = 横、-1 = 真下）。鏡の面の向きは (-sin, cos) なので cos
				const float upward = std::cos(math::DegToRad(angleDeg));
				const float middle = (faceTiltUpDeg + faceTiltDownDeg) * 0.5f;
				const float halfDiff = (faceTiltUpDeg - faceTiltDownDeg) * 0.5f;
				return middle + halfDiff * upward;
			}

			/**
			 * @brief 鏡の傾きが angleDeg のときのモデルの回転
			 * @details 先に面を手前へ傾けてから、Z 軸まわりに鏡の傾きだけ回す
			 */
			Quaternion MakeRotation(const float angleDeg) const
			{
				// X 軸まわりに負の向きに回すと、+Y の面が -Z（カメラ側）を向く
				Quaternion tilt;
				tilt.SetRotationDegX(-CalcFaceTiltDeg(angleDeg));
				Quaternion spin;
				spin.SetRotationDegZ(angleDeg);
				// Multiply(a, b) は、a を先に、b をあとに回す回転になる
				Quaternion rotation;
				rotation.Multiply(tilt, spin);
				return rotation;
			}

			/** 長さ length の鏡のモデルの大きさ（X:長さ / Y:厚さ / Z:奥行き） */
			Vector3 MakeSize(const float length) const
			{
				return Vector3(length, thickness, depth);
			}
		};
	}
}
