#pragma once


/**
 * @file RenderCompare.h
 * @brief 描画の機能を「あり／なし」で比べるための設定（デバッグウィンドウの「Render Compare」で変える）
 * @details
 *   - ライティングの段階と影の方法は model.fx で切り替える（SceneLight が定数バッファに入れて渡す）
 *   - アウトライン・ブルーム・被写界深度は、RenderingEngine が画面の左側だけ掛けないようにする
 *   - 「画面を左右に分ける」がオンのときは、分ける線より左だけが比べる設定になり、右はいつもの見た目のまま
 */
namespace nsK2EngineLow
{
	/** ライティングをどこまで計算するか（数字は model.fx の LIGHTING_STEP_ と同じ） */
	enum class LightingStep : int
	{
		Full = 0,		// いつもの見た目（全部）
		AlbedoOnly,		// 色（テクスチャ）だけ。ライトなし
		Ambient,		// ＋環境光
		Diffuse,		// ＋拡散反射（平行光）
		Specular,		// ＋鏡面反射（スペキュラマップ込み）
		NormalMap,		// ＋ノーマルマップ（ポイントライトだけ足さない）
		Num
	};

	/** 影の方法（数字は model.fx の SHADOW_MODE_ と同じ） */
	enum class ShadowMode : int
	{
		VSM = 0,		// いつもの影（縁がやわらかい）
		None,			// 影なし
		Hard,			// 1点だけくらべる影（縁がギザギザ）
		PCF,			// まわり 3×3 点でくらべる影
		Num
	};

	/** 画面を左右に分けたとき、左側だけ掛けない後処理 */
	struct LeftSideOff
	{
		bool outline = false;
		bool bloom = false;
		bool dof = false;
	};

	/** model.fx の compareMode（int4）と同じ並び */
	struct RenderCompareShaderData
	{
		int lightingStep = 0;	// LightingStep
		int shadowMode = 0;		// ShadowMode
		int splitX = 0;			// 画面を分ける位置（メインの描画先のピクセル）
		int isSplit = 0;		// 1 なら、splitX より左だけ比べる設定にする
	};
	static_assert(sizeof(RenderCompareShaderData) == 16, "RenderCompareShaderData は int4 が1つ（model.fx の compareMode と同じ並び）");

	/**
	 * @brief 描画を比べるための設定
	 * @details 値はデバッグウィンドウ（RenderCompareEditor）から直接変える。最初はいつもの見た目と同じ
	 */
	struct RenderCompareSetting
	{
		LightingStep lightingStep = LightingStep::Full;
		ShadowMode shadowMode = ShadowMode::VSM;

		/** 影をカメラのまわりに出す（オフのときは、今まで通りワールドの原点のまわりだけ） */
		bool isShadowFollowCamera = false;

		/** 画面を左右に分ける（左 = 比べる設定、右 = いつもの見た目） */
		bool isSplit = false;
		/** 分ける位置（0 = 左端、1 = 右端） */
		float splitRate = 0.5f;
		/** 左側だけ掛けない後処理 */
		LeftSideOff leftSideOff;

		/**
		 * @brief model.fx に渡す値を作る
		 * @param screenWidth メインの描画先の幅（ピクセル）
		 */
		RenderCompareShaderData MakeShaderData(float screenWidth) const
		{
			RenderCompareShaderData data;
			data.lightingStep = static_cast<int>(lightingStep);
			data.shadowMode = static_cast<int>(shadowMode);
			data.splitX = static_cast<int>(screenWidth * splitRate);
			data.isSplit = isSplit ? 1 : 0;
			return data;
		}

		/**
		 * @brief 後処理を画面の右側だけに掛けるか
		 * @param isOffOnLeft その後処理が「左側だけ掛けない」になっているか（leftSideOff のどれか）
		 */
		bool IsRightSideOnly(bool isOffOnLeft) const
		{
			return isSplit && isOffOnLeft;
		}

		/** 画面の右側（分ける位置から右）の範囲 */
		D3D12_RECT MakeRightSideRect(float width, float height) const
		{
			D3D12_RECT rect;
			rect.left = static_cast<LONG>(width * splitRate);
			rect.top = 0;
			rect.right = static_cast<LONG>(width);
			rect.bottom = static_cast<LONG>(height);
			return rect;
		}

		/**
		 * @brief 影を出す範囲の真ん中
		 * @param cameraTarget カメラの注視点
		 */
		Vector3 GetShadowCenter(const Vector3& cameraTarget) const
		{
			return isShadowFollowCamera ? cameraTarget : Vector3::Zero;
		}
	};
}
