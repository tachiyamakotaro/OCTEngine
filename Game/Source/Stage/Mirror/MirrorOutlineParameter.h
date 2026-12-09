#pragma once


/**
 * @file MirrorOutlineParameter.h
 * @brief 反射鏡の縁取り（鏡のまわりの線）の調整値
 * @details 値を足すときは、このファイル・MirrorLookEditor・仕様書の「調整値」の表の3か所を直す
 */
namespace app
{
	namespace stage
	{
		/**
		 * @brief どの鏡に縁取りを付けるか
		 */
		struct MirrorOutlineTarget
		{
			/** 回せる鏡（isRotatable） */
			bool isRotatable = true;
			/** 動かせる鏡（isMovable） */
			bool isMovable = true;
			/** 回せず、動かせない鏡（固定の鏡） */
			bool isFixed = true;
		};


		/**
		 * @brief 反射鏡の縁取りの調整値
		 */
		struct MirrorOutlineParameter
		{
			/** 縁取りを出すか */
			bool isVisible = true;
			/** 線の色 */
			float color[3] = { 1.0f, 1.0f, 1.0f };
			/** 明るさ（色にかける。1 より大きいとブルームで光る） */
			float brightness = 1.0f;
			/** 濃さ（0 = 見えない、1 = 下が透けない） */
			float opacity = 1.0f;
			/** 線の太さ（画面のピクセル。寄っても引いても同じ太さに見える） */
			float widthPx = 2.0f;
			/** どの鏡に付けるか */
			MirrorOutlineTarget target;
		};
	}
}
