/**
 * @file MirrorOutlineRenderer.cpp
 * @brief 反射鏡のまわりに縁取り（色の付いた線）を描く
 */
#include "stdafx.h"
#include "MirrorOutlineRenderer.h"

#include "Source/Core/Math/MathUtil.h"
#include "Source/Stage/Gimmick/LightMirror.h"
#include "Source/Stage/Mirror/MirrorShape.h"
#include "Source/Stage/Stage.h"
#include <cmath>


namespace
{
	/** 鏡のモデル（GimmickRenderer の反射鏡と同じ。1辺100の箱・原点は中心・Y-up） */
	const char* MODEL_PATH = "Assets/modelData/gimmick/light_mirror.tkm";
	/** モデルの元の大きさ（1辺） */
	constexpr float MODEL_SIZE = 100.0f;
	/** シェーダーのファイル */
	const char* SHADER_PATH = "Assets/shader/mirrorOutline.fx";
	/** ピクセルシェーダーの関数名 */
	const char* PS_ENTRY = "PSMainMirrorOutline";


	/**
	 * @brief 画面の1ピクセルが、ワールドでどれだけの長さか（注視点の奥行きで）
	 * @details 平行投影：画面の縦に映る長さ ÷ 画面の縦のピクセル数
	 *          透視投影：注視点までの距離で画面の縦に映る長さ ÷ 画面の縦のピクセル数
	 */
	float CalcWorldPerPixel(const Camera& camera, const bool isOrtho)
	{
		const float screenHeight = static_cast<float>(FRAME_BUFFER_H);
		if (isOrtho)
		{
			return camera.GetHeight() / screenHeight;
		}
		const Vector3 toTarget = camera.GetTarget() - camera.GetPosition();
		const float viewHeight = 2.0f * toTarget.Length() * std::tan(camera.GetViewAngle() * 0.5f);
		return viewHeight / screenHeight;
	}
}


namespace app
{
	namespace stage
	{
		void MirrorOutlineRenderer::Init(const MirrorOutlineParameter& parameter)
		{
			m_parameter = parameter;
			m_initialParameter = parameter;
			m_models.clear();
			m_count = 0;
			m_isInited = true;
		}


		void MirrorOutlineRenderer::Update(const Stage& stage, const MirrorShape& shape, const Camera& camera, const bool isOrtho)
		{
			if (!m_isInited)
			{
				return;
			}
			m_count = 0;
			if (!m_parameter.isVisible || m_parameter.opacity <= 0.0f || m_parameter.widthPx <= 0.0f)
			{
				return;
			}

			// 線の太さ（ピクセル）を、ワールドの長さに直す
			const float widthWorld = m_parameter.widthPx * CalcWorldPerPixel(camera, isOrtho);
			for (const LightMirror& mirror : stage.GetGimmicks().View<LightMirror>())
			{
				if (IsTarget(mirror))
				{
					Put(mirror, shape, widthWorld);
				}
			}
		}


		void MirrorOutlineRenderer::Draw(RenderContext& rc)
		{
			if (m_count == 0)
			{
				return;
			}
			// 線の色はどの鏡も同じなので、全部のモデルが同じ値を使う
			m_constants.light = SceneLight::GetInstance()->GetSceneLight();
			const float brightness = math::Max(m_parameter.brightness, 0.0f);
			m_constants.color = Vector4(
				m_parameter.color[0] * brightness,
				m_parameter.color[1] * brightness,
				m_parameter.color[2] * brightness,
				math::Clamp01(m_parameter.opacity));

			RenderingEngine* renderingEngine = RenderingEngine::GetInstance();
			for (size_t i = 0; i < m_count; ++i)
			{
				renderingEngine->AddRenderObject(*m_models[i]);
			}
		}


		bool MirrorOutlineRenderer::IsTarget(const LightMirror& mirror) const
		{
			const MirrorOutlineTarget& target = m_parameter.target;
			if (mirror.isRotatable && target.isRotatable)
			{
				return true;
			}
			if (mirror.isMovable && target.isMovable)
			{
				return true;
			}
			const bool isFixed = !mirror.isRotatable && !mirror.isMovable;
			return isFixed && target.isFixed;
		}


		void MirrorOutlineRenderer::Put(const LightMirror& mirror, const MirrorShape& shape, const float widthWorld)
		{
			// 鏡と同じ所・同じ傾きに、線の太さの分だけ大きくして置く（両側に太るので、太さの2倍）
			const float grow = widthWorld * 2.0f;
			const Vector3 size = shape.MakeSize(mirror.length);
			const Vector3 scale(
				(size.x + grow) / MODEL_SIZE,
				(size.y + grow) / MODEL_SIZE,
				(size.z + grow) / MODEL_SIZE);

			Model& model = Acquire();
			model.UpdateWorldMatrix(Vector3(mirror.center.x, mirror.center.y, 0.0f), shape.MakeRotation(mirror.angleDeg), scale);
		}


		Model& MirrorOutlineRenderer::Acquire()
		{
			// Model の初期化は重いので、足りなくなったときだけ増やし、毎フレーム使い回す
			if (m_count >= m_models.size())
			{
				auto model = std::make_unique<Model>();

				ModelInitData initData;
				initData.m_tkmFilePath = MODEL_PATH;
				initData.m_fxFilePath = SHADER_PATH;
				initData.m_vsEntryPointFunc = "VSMain";
				initData.m_vsSkinEntryPointFunc = "VSMain";
				initData.m_psEntryPointFunc = PS_ENTRY;
				initData.m_modelUpAxis = enModelUpAxisY;
				// 裏側の面だけ描く（表側の面を消す）。手前の鏡に隠れない、まわりの細い所だけが見える
				initData.m_cullMode = D3D12_CULL_MODE_FRONT;
				// メインのレンダーターゲット（RenderingEngine の m_mainRenderTarget）と同じ形式
				initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
				// シェーダーに渡す値（b1）。全部のモデルが同じ値を使う
				initData.m_expandConstantBuffer = &m_constants;
				initData.m_expandConstantBufferSize = sizeof(Constants);
				// model.fx は t10 のシャドウマップを使うので、ModelRender と同じくつないでおく
				initData.m_expandShaderResoruceView[0] = &RenderingEngine::GetInstance()->GetShadowMapTexture();
				// 半透明：深度は書かない（あとから描く暗がりの板や光の邪魔をしない）。深度テストはする（鏡や手前の物に隠れる）
				initData.m_alphaBlendMode = AlphaBlendMode_Trans;
				initData.m_isDepthWrite = false;
				initData.m_isDepthTest = true;
				model->Init(initData);

				m_models.push_back(std::move(model));
			}
			return *m_models[m_count++];
		}
	}
}
