#pragma once


/**
 * @file MuralParameter.h
 * @brief 壁画（Mural）の見た目の調整値（全部の壁画に共通）
 */
namespace app
{
	namespace stage
	{
		/**
		 * @brief 壁画を置く奥行き
		 * @details カメラは手前（-Z）から見ている。地形ブロックは Z = -150〜150（奥行き 300）、
		 *          背景の手前の回廊は Z = 450（BackgroundParameter）。その間に立てる。
		 */
		struct MuralPlacement
		{
			/** 壁の奥行きの真ん中（地形の奥の面 150 のすぐ奥） */
			float z = 175.0f;
			/** 壁の厚さ（真正面から見るので、見た目にはほとんど関係ない） */
			float thickness = 10.0f;
		};


		/**
		 * @brief 残った壁（石）の見た目
		 */
		struct MuralWallStyle
		{
			/** 石のテクスチャ1枚ぶんのワールドの長さ（StageRenderer の stoneTextureWorldSize と同じにすると、地形の石とそろう） */
			float stoneTextureWorldSize = 200.0f;
			/** 壁の明るさ（地形と同じ明るさだと乗れる足場に見えるので、少し暗くして奥の壁に見せる） */
			float brightness = 0.7f;
			/** 崩れた端のまわり・ひびの暗さ（0 なら暗くしない） */
			float edgeDarkness = 0.6f;
		};


		/**
		 * @brief 壁に描かれた白い線（チョークで描いたような絵）の見た目
		 */
		struct MuralChalkStyle
		{
			/** 線の色 */
			float color[3] = { 0.93f, 0.89f, 0.80f };
			/** 線の濃さ（1 で線の色そのまま。小さいほど石が透けて、うすく描いたように見える） */
			float opacity = 0.85f;
			/** 線が自分で光る強さ（暗い所でも読めるように。1 を超えるとブルームで光る） */
			float glow = 0.25f;
		};


		/**
		 * @brief 壁画の調整値
		 */
		struct MuralParameter
		{
			/** 描くか */
			bool isVisible = true;
			/** 置く奥行き */
			MuralPlacement placement;
			/** 残った壁 */
			MuralWallStyle wall;
			/** 白い線 */
			MuralChalkStyle chalk;
		};
	}
}
