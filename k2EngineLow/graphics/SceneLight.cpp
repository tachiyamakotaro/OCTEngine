#include "k2EngineLowPreCompile.h"

#include "RenderingEngine.h"
#include "SceneLight.h"


namespace nsK2EngineLow
{
	SceneLight* SceneLight::m_instance = nullptr;

	void SceneLight::Init()
	{
		m_light.ambient = { 0.6f, 0.6f, 0.6f };
		m_light.direction = { 1.0f, -1.0f, 0.0f };
		m_light.direction.Normalize();
		m_light.ligColor = { 0.6f, 0.7f, 0.4f };
		m_light.specPow = 0.5f;
		m_light.shadowBias = 0.001f;
		m_light.specIntensity = 5.0f;

		for (int i = 0; i < MAX_POINT_LIGHT; i++)
		{
			m_light.ptLights[i].direction = { 0.0f, -1.0f, 0.0f };
			m_light.ptLights[i].angle = 0.0f;
		}
	}

	void SceneLight::Update()
	{
		m_light.eyePos = g_camera3D->GetPosition();
		//m_light.mLVP = RenderingEngine::GetInstance()->GetLightCamera().GetViewProjectionMatrix();

		RenderingEngine* renderingEngine = RenderingEngine::GetInstance();

		// ライトカメラをライト方向に追従させてから LVP を取る（md Step 2-2）
		// 影を出す範囲の真ん中は、ふだんはワールドの原点。比べる設定で「カメラのまわり」にもできる
		const Vector3 shadowCenter = renderingEngine->GetRenderCompare().GetShadowCenter(g_camera3D->GetTarget());
		Camera& lightCamera = renderingEngine->GetLightCamera();
		Vector3 lightCameraPos = m_light.direction;
		lightCameraPos.Scale(-1000.0f);            // ライトの向きの逆側に置く
		lightCameraPos += shadowCenter;
		lightCamera.SetPosition(lightCameraPos);
		lightCamera.SetTarget(shadowCenter);
		lightCamera.Update();

		m_light.mLVP = lightCamera.GetViewProjectionMatrix();

		// 描画を比べるための値（ライティングの段階・影の方法・画面を分ける位置）
		m_light.compare = renderingEngine->MakeCompareShaderData();
	}
}