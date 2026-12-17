#include "k2EngineLowPreCompile.h"

#include "RenderingEngine.h"

namespace nsK2EngineLow
{
	RenderingEngine* RenderingEngine::m_instance = nullptr;

	namespace
	{
		constexpr float FRAME_BUFFER_W = 1920.0f;
		constexpr float FRAME_BUFFER_H = 1080.0f;
	}

	RenderingEngine::RenderingEngine()
	{
		float clearColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
		m_shadowMap.Create(
			1024,
			1024,
			1,
			1,
			DXGI_FORMAT_R32G32_FLOAT,   // VSM：(深度, 深度の2乗)
			DXGI_FORMAT_D32_FLOAT,
			clearColor
		);
		// シャドウマップを Create した後に初期化する
		m_shadowBlur.Init(&m_shadowMap.GetRenderTargetTexture());

		float mainClearColor[4] = { 0.5f, 0.5f, 0.5f, 100000.0f };
		m_mainRenderTarget.Create(
			FRAME_BUFFER_W,
			FRAME_BUFFER_H,
			1,
			1,
			DXGI_FORMAT_R16G16B16A16_FLOAT,
			DXGI_FORMAT_D32_FLOAT,
			mainClearColor
		);
		m_screenBlur.Init(&m_mainRenderTarget.GetRenderTargetTexture());

		SpriteInitData spriteInitData;
		spriteInitData.m_width = FRAME_BUFFER_W;
		spriteInitData.m_height = FRAME_BUFFER_H;
		spriteInitData.m_fxFilePath = "Assets/shader/sprite.fx";
		spriteInitData.m_textures[0] = &m_mainRenderTarget.GetRenderTargetTexture();
		m_copyToFrameBufferSprite.Init(spriteInitData);

		spriteInitData.m_textures[0] = &m_screenBlur.GetBokeTexture();   // VSM：ぼかし後のシャドウマップを渡す
		m_copyBlurToFrameBufferSprite.Init(spriteInitData);


		float luminanceClearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
		m_luminanceRenderTarget.Create(
			FRAME_BUFFER_W,
			FRAME_BUFFER_H,
			1,
			1,
			DXGI_FORMAT_R16G16B16A16_FLOAT,
			DXGI_FORMAT_D32_FLOAT,
			luminanceClearColor
		);

		// 輝度抽出：mainRT → luminanceRT
		{
			SpriteInitData initData;
			initData.m_textures[0] = &m_mainRenderTarget.GetRenderTargetTexture();
			initData.m_fxFilePath = "Assets/shader/samplingLuminance.fx";
			initData.m_width = m_luminanceRenderTarget.GetWidth();
			initData.m_height = m_luminanceRenderTarget.GetHeight();
			initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
			initData.m_expandConstantBuffer = &m_bloomThreshold;
			initData.m_expandConstantBufferSize = sizeof(m_bloomThreshold);
			m_luminanceSprite.Init(initData);
		}

		// デュアルブラー：渡す元テクスチャだけが違う！
		m_bloomBlur.Init(&m_luminanceRenderTarget.GetRenderTargetTexture());   // 輝度抽出の後の絵
		m_dofBlur.Init(&m_mainRenderTarget.GetRenderTargetTexture());          // ★mainRT を直接（輝度抽出を通さない）

		{
			SpriteInitData initData;
			initData.m_textures[0] = &m_mainRenderTarget.GetRenderTargetTexture();   // t0：くっきり版（α = 距離）
			initData.m_textures[1] = &m_dofBlur.GetResultTexture();                  // t1：ボケ版
			initData.m_fxFilePath = "Assets/shader/dof.fx";
			initData.m_width = FRAME_BUFFER_W;
			initData.m_height = FRAME_BUFFER_H;
			initData.m_expandConstantBuffer = &m_dofParam;
			initData.m_expandConstantBufferSize = sizeof(m_dofParam);
			m_dofSprite.Init(initData);
		}

		// 加算合成：ブルームのぼかし結果を mainRT に足す
		{
			SpriteInitData initData;
			initData.m_textures[0] = &m_bloomBlur.GetResultTexture();   // ★DualBlur の結果
			initData.m_fxFilePath = "Assets/shader/sprite.fx";
			initData.m_width = FRAME_BUFFER_W;
			initData.m_height = FRAME_BUFFER_H;
			initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
			initData.m_alphaBlendMode = AlphaBlendMode_Add;     // 上書きではなく「足す」
			m_bloomAddSprite.Init(initData);
		}

		// アウトライン（黒い縁）
		{
			m_outlineParam.screenSize[0] = FRAME_BUFFER_W;
			m_outlineParam.screenSize[1] = FRAME_BUFFER_H;

			float outlineClearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
			m_outlineRenderTarget.Create(
				FRAME_BUFFER_W,
				FRAME_BUFFER_H,
				1,
				1,
				DXGI_FORMAT_R16G16B16A16_FLOAT,	// mainRT と同じ（α = カメラからの距離も残す）
				DXGI_FORMAT_UNKNOWN,
				outlineClearColor
			);

			// 線を引く：mainRT → m_outlineRenderTarget
			SpriteInitData initData;
			initData.m_textures[0] = &m_mainRenderTarget.GetRenderTargetTexture();
			initData.m_fxFilePath = "Assets/shader/outline.fx";
			initData.m_width = FRAME_BUFFER_W;
			initData.m_height = FRAME_BUFFER_H;
			initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
			initData.m_expandConstantBuffer = &m_outlineParam;
			initData.m_expandConstantBufferSize = sizeof(m_outlineParam);
			m_outlineSprite.Init(initData);

			// 書き戻す：m_outlineRenderTarget → mainRT（sprite.fx はαもそのまま写す）
			SpriteInitData copyInitData;
			copyInitData.m_textures[0] = &m_outlineRenderTarget.GetRenderTargetTexture();
			copyInitData.m_fxFilePath = "Assets/shader/sprite.fx";
			copyInitData.m_width = FRAME_BUFFER_W;
			copyInitData.m_height = FRAME_BUFFER_H;
			copyInitData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
			m_copyOutlineToMainSprite.Init(copyInitData);
		}

		// 位置と注視点は SceneLight::Update でライト方向から毎フレーム決める
		m_lightCamera.SetUp(1, 0, 0);
		m_lightCamera.SetWidth(2000.0f);
		m_lightCamera.SetHeight(2000.0f);
		m_lightCamera.SetUpdateProjMatrixFunc(Camera::enUpdateProjMatrixFunc_Ortho);
		m_lightCamera.Update();
	}

	void RenderingEngine::Execute(RenderContext& rc)
	{
		rc.WaitUntilToPossibleSetRenderTarget(m_shadowMap);
		rc.SetRenderTargetAndViewport(m_shadowMap);
		rc.ClearRenderTargetView(m_shadowMap);

		for (auto model : m_shadowCasters)
		{
			model->Draw(rc, m_lightCamera);
		}
		m_shadowCasters.clear();
		rc.WaitUntilFinishDrawingToRenderTarget(m_shadowMap);

		// VSM：シャドウマップをぼかす（画面に戻す前に）
		m_shadowBlur.ExecuteOnGPU(rc, m_shadowBlurPower);

		//g_graphicsEngine->ChangeRenderTargetToFrameBuffer(rc);
		//rc.SetViewportAndScissor(g_graphicsEngine->GetFrameBufferViewport());

		rc.WaitUntilToPossibleSetRenderTarget(m_mainRenderTarget);
		rc.SetRenderTargetAndViewport(m_mainRenderTarget);
		rc.ClearRenderTargetView(m_mainRenderTarget);
		for (auto model : m_models)
		{
			model->Draw(rc);
		}
		rc.WaitUntilFinishDrawingToRenderTarget(m_mainRenderTarget);

		// アウトライン（黒い縁）：モデルを描き終えたあと、エフェクトとブルームの前に引く
		// （霧などのエフェクトに線が付かないように、エフェクトは線を引いたあとに描く）
		if (m_isEnableOutline)
		{
			// ① mainRT を読んで、線を引いた絵を m_outlineRenderTarget に描く
			rc.WaitUntilToPossibleSetRenderTarget(m_outlineRenderTarget);
			rc.SetRenderTargetAndViewport(m_outlineRenderTarget);
			m_outlineSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
			m_outlineSprite.Draw(rc);
			rc.WaitUntilFinishDrawingToRenderTarget(m_outlineRenderTarget);

			// ② mainRT に書き戻す（ここで Clear しない）
			rc.WaitUntilToPossibleSetRenderTarget(m_mainRenderTarget);
			rc.SetRenderTargetAndViewport(m_mainRenderTarget);
			m_copyOutlineToMainSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
			// 画面を左右に分けて比べるときは、右側だけ線を引いた絵に書き戻す
			DrawPostEffect(rc, m_copyOutlineToMainSprite, FRAME_BUFFER_W, FRAME_BUFFER_H, m_compare.leftSideOff.outline);
			rc.WaitUntilFinishDrawingToRenderTarget(m_mainRenderTarget);
		}

		// エフェクト
		rc.WaitUntilToPossibleSetRenderTarget(m_mainRenderTarget);
		rc.SetRenderTargetAndViewport(m_mainRenderTarget);
		EffectEngine::GetInstance()->Draw();
		rc.WaitUntilFinishDrawingToRenderTarget(m_mainRenderTarget);

		if (m_isEnableBloom)
		{
			// ① 輝度抽出：mainRT → luminanceRT
			rc.WaitUntilToPossibleSetRenderTarget(m_luminanceRenderTarget);
			rc.SetRenderTargetAndViewport(m_luminanceRenderTarget);
			rc.ClearRenderTargetView(m_luminanceRenderTarget);      // clip で捨てた所を黒にするため必須
			m_luminanceSprite.Draw(rc);
			rc.WaitUntilFinishDrawingToRenderTarget(m_luminanceRenderTarget);

			// ②③ デュアルブラー（down × 4 → up × 3）
			m_bloomBlur.ExecuteOnGPU(rc);

			// ④ 加算合成：描き先を mainRT に戻して、ぼかした光を足す
			rc.WaitUntilToPossibleSetRenderTarget(m_mainRenderTarget);
			rc.SetRenderTargetAndViewport(m_mainRenderTarget);

			// ※ここで Clear しない！（せっかく描いたシーンが消える）
			m_bloomAddSprite.SetMulColor(Vector4(m_bloomIntensity, m_bloomIntensity, m_bloomIntensity, 1.0f));
			// 画面を左右に分けて比べるときは、右側だけ光を足す
			DrawPostEffect(rc, m_bloomAddSprite, FRAME_BUFFER_W, FRAME_BUFFER_H, m_compare.leftSideOff.bloom);
			rc.WaitUntilFinishDrawingToRenderTarget(m_mainRenderTarget);
		}

		// 後でポストプロセスのパスを入れていく
		if (m_screenBlurPower > 0.0f)
		{
			m_screenBlur.ExecuteOnGPU(rc, m_screenBlurPower);

			g_graphicsEngine->ChangeRenderTargetToFrameBuffer(rc);
			rc.SetViewportAndScissor(g_graphicsEngine->GetFrameBufferViewport());
			m_copyBlurToFrameBufferSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
			m_copyBlurToFrameBufferSprite.Draw(rc);
		}
		else if (m_isEnableDof)
		{
			// ボケ版を作る（ブルームを足し終わった mainRT をぼかす）
			m_dofBlur.ExecuteOnGPU(rc);

			// くっきり版とボケ版を距離でブレンドして、フレームバッファへ
			g_graphicsEngine->ChangeRenderTargetToFrameBuffer(rc);
			D3D12_VIEWPORT& viewport = g_graphicsEngine->GetFrameBufferViewport();
			rc.SetViewportAndScissor(viewport);
			if (m_compare.IsRightSideOnly(m_compare.leftSideOff.dof))
			{
				// 画面を左右に分けて比べるときは、先にボケなしの絵を全体に描いておき、右側だけ上から描く
				m_copyToFrameBufferSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
				m_copyToFrameBufferSprite.Draw(rc);
			}
			m_dofSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
			DrawPostEffect(rc, m_dofSprite, viewport.Width, viewport.Height, m_compare.leftSideOff.dof);
		}
		else
		{
			// ぼかしなしの場合は、メインレンダーターゲットのテクスチャをフレームバッファにコピーする
			g_graphicsEngine->ChangeRenderTargetToFrameBuffer(rc);
			m_copyToFrameBufferSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
			m_copyToFrameBufferSprite.Draw(rc);
		}

		//g_graphicsEngine->ChangeRenderTargetToFrameBuffer(rc);
		//m_copyToFrameBufferSprite.Update(Vector3::Zero, Quaternion::Identity, Vector3::One);
		//m_copyToFrameBufferSprite.Draw(rc);

				// 2D の画像は、3D の絵をフレームバッファに描き終えたあとに描く
		for (auto sprite : m_sprites2D)
		{
			sprite->Draw(rc);
		}
		m_sprites2D.clear();

		m_models.clear();

		m_models.clear();
	}

	RenderCompareShaderData RenderingEngine::MakeCompareShaderData() const
	{
		// model.fx の SV_POSITION はメインの描画先のピクセルなので、その幅で分ける位置を決める
		return m_compare.MakeShaderData(FRAME_BUFFER_W);
	}

	void RenderingEngine::DrawPostEffect(RenderContext& rc, Sprite& sprite, float width, float height, bool isOffOnLeft)
	{
		if (!m_compare.IsRightSideOnly(isOffOnLeft))
		{
			sprite.Draw(rc);
			return;
		}

		// はさみで切る範囲（シザー矩形）を右側だけにして描き、描いたら画面全体に戻す
		D3D12_RECT rightSide = m_compare.MakeRightSideRect(width, height);
		rc.SetScissorRect(rightSide);
		sprite.Draw(rc);

		D3D12_RECT whole;
		whole.left = 0;
		whole.top = 0;
		whole.right = static_cast<LONG>(width);
		whole.bottom = static_cast<LONG>(height);
		rc.SetScissorRect(whole);
	}

}
