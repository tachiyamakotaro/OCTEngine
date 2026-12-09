/**
 * @file StageRenderer.cpp
 * @brief ステージの地形をモデルで描く
 */
#include "stdafx.h"
#include "StageRenderer.h"
#include "Stage.h"
#include "Source/Render/MirrorReflection.h"


namespace app
{
	namespace stage
	{
		void StageRenderer::Init(const Config& config)
		{
			m_config = config;
			m_blocks = ModelGroup();

			// 地形ブロック：ワールド座標から UV を作るシェーダー（石の大きさをそろえる）。ライトの値は Draw で毎フレーム写す
			m_stoneConstants = StoneConstants();
			m_stoneConstants.texture[0] = m_config.stoneTextureWorldSize;
			m_blocks.shader.fxFilePath = m_config.blockFxFilePath;
			m_blocks.shader.psEntryPointFunc = m_config.isShadowReceiver ? "PSMainStage" : "PSMainStageNoShadow";
			m_blocks.shader.constants = &m_stoneConstants;
			m_blocks.shader.constantsSize = sizeof(StoneConstants);

			// 動く床・動く壁の本体とパネル：たまった量で色を変える（solarPanel.fx。足場ごとに色が違うので、1つずつ定数バッファを持つ）
			ResetSolarPool(m_solarBodies, m_config.movingBlockModelPath, "PSMainSolarBody");
			ResetSolarPool(m_solarPanels, m_config.solarPanelModelPath, "PSMainSolarPanel");

			m_isInited = true;
		}


		void StageRenderer::Update(const Stage& stage)
		{
			if (!m_isInited)
			{
				return;
			}

			// 地形ブロック
			m_blocks.rects.clear();
			for (const StageBlock& block : stage.GetGimmicks().View<StageBlock>())
			{
				m_blocks.rects.push_back(block.rect);
			}
			UpdateGroup(m_blocks, m_config.modelPath, stage.GetBackMirror());

			// 動く床・動く壁（本体とパネル。たまった量で、空の色 → 満タンの色に変わる）
			m_solarBodies.activeCount = 0;
			m_solarPanels.activeCount = 0;
			for (const MovingBlock& block : stage.GetGimmicks().View<MovingBlock>())
			{
				PlaceSolarBlock(block);
			}
		}


		void StageRenderer::Draw(RenderContext& rc)
		{
			// 地形ブロックは自分の定数バッファを持っているので、ライトの値（カメラの位置など）と石の大きさを写す
			// （石の大きさは ImGui で変えられるように、毎フレーム写す）
			const SceneLightData& light = SceneLight::GetInstance()->GetSceneLight();
			m_stoneConstants.light = light;
			m_stoneConstants.texture[0] = m_config.stoneTextureWorldSize;

			DrawGroup(rc, m_blocks);
			DrawSolarPool(m_solarBodies, light);
			DrawSolarPool(m_solarPanels, light);
		}


		void StageRenderer::UpdateGroup(ModelGroup& group, const std::string& modelPath, const BackMirror& mirror)
		{
			const size_t count = group.rects.size();

			// 本物
			Reserve(group.models, count, D3D12_CULL_MODE_BACK, modelPath, group.shader);
			for (size_t i = 0; i < count; ++i)
			{
				Place(*group.models[i], group.rects[i], false, 0.0f);
			}
			group.activeCount = count;

			// 鏡に映った像
			group.activeReflectionCount = 0;
			if (mirror.isEnabled)
			{
				Reserve(group.reflectionModels, count, D3D12_CULL_MODE_FRONT, modelPath, group.shader);
				for (size_t i = 0; i < count; ++i)
				{
					Place(*group.reflectionModels[i], group.rects[i], true, mirror.planeZ);
				}
				group.activeReflectionCount = count;
			}
		}


		void StageRenderer::DrawGroup(RenderContext& rc, ModelGroup& group)
		{
			// ModelRender::Draw と同じく、描く物として登録する（実際に描くのは RenderingEngine）
			RenderingEngine* renderingEngine = RenderingEngine::GetInstance();
			for (size_t i = 0; i < group.activeCount; ++i)
			{
				renderingEngine->AddRenderObject(*group.models[i]);
			}
			for (size_t i = 0; i < group.activeReflectionCount; ++i)
			{
				renderingEngine->AddRenderObject(*group.reflectionModels[i]);
			}
		}


		void StageRenderer::Place(Model& model, const math::Rect& rect, const bool isReflected, const float planeZ)
		{
			Vector3 position;
			Vector3 scale;
			CalcTransform(rect, m_config.depth, position, scale);

			// 地形は回転しないので、鏡に映すのは位置と拡大率だけでよい
			if (isReflected)
			{
				position = render::ReflectPositionZ(position, planeZ);
				scale = render::ReflectScaleZ(scale);
			}
			model.UpdateWorldMatrix(position, Quaternion::Identity, scale);
		}


		void StageRenderer::CalcTransform(const math::Rect& rect, const float depth, Vector3& outPosition, Vector3& outScale) const
		{
			const Vector3& size = m_config.modelSize;
			const float centerX = (rect.min.x + rect.max.x) * 0.5f;
			if (m_config.isPlane)
			{
				// 板はブロックの上面に置く（モデルの原点は板の中心）
				outPosition = Vector3(centerX, rect.max.y, 0.0f);
				outScale = Vector3(rect.Width() / size.x, 1.0f, depth / size.z);
			}
			else
			{
				// 箱は幅・高さ・奥行きに拡大する
				// 原点が底面なら下端に、箱の中心なら矩形の中心に置く
				const float y = m_config.isPivotAtBottom ? rect.min.y : (rect.min.y + rect.max.y) * 0.5f;
				outPosition = Vector3(centerX, y, 0.0f);
				outScale = Vector3(rect.Width() / size.x, rect.Height() / size.y, depth / size.z);
			}
		}


		void StageRenderer::PlaceSolarBlock(const MovingBlock& block)
		{
			// たまった量で、空の色 → 満タンの色（本体は緑茶色 → 黄色、パネルは黒 → 白。色は Config を変えるだけで変えられる）
			const float rate = math::Clamp01(block.GetPanelBrightness());
			const GlowColor bodyColor = GlowColor::Lerp(m_config.bodyEmptyColor, m_config.bodyFullColor, rate);
			const GlowColor panelColor = GlowColor::Lerp(m_config.panelEmptyColor, m_config.panelFullColor, rate);

			PlaceSolarBody(block.GetCurrentRect(), bodyColor);
			PlacePanel(block.GetPanelRect(), panelColor, false);
			// 手前の面全体のパネル（見やすくするため。同じように光る）
			if (block.hasFrontPanel)
			{
				PlacePanel(block.GetCurrentRect(), panelColor, true);
			}
		}


		void StageRenderer::PlaceSolarBody(const math::Rect& blockRect, const GlowColor& color)
		{
			Vector3 position;
			Vector3 scale;
			CalcTransform(blockRect, m_config.depth, position, scale);
			AcquireSolarModel(m_solarBodies).Place(color, blockRect.min, position, scale);
		}


		void StageRenderer::PlacePanel(const math::Rect& panelRect, const GlowColor& color, const bool isFront)
		{
			// ブロックの面にぴったり重なるとちらつくので、パネルはブロックより少しだけ大きくする
			constexpr float PANEL_MARGIN = 1.0f;
			const math::Rect drawRect{
				{ panelRect.min.x - PANEL_MARGIN, panelRect.min.y - PANEL_MARGIN },
				{ panelRect.max.x + PANEL_MARGIN, panelRect.max.y + PANEL_MARGIN }
			};
			Vector3 position;
			Vector3 scale;
			if (isFront)
			{
				// 手前の面に貼る薄い板（厚さ PANEL_MARGIN * 2）。ブロックの手前の面（Z = -奥行きの半分）のすぐ手前に置く
				// （横の面の帯も手前に PANEL_MARGIN だけはみ出しているので、それよりさらに手前にして、重なってちらつかないようにする）
				CalcTransform(drawRect, PANEL_MARGIN * 2.0f, position, scale);
				position.z = -m_config.depth * 0.5f - PANEL_MARGIN;
			}
			else
			{
				// 面の帯を、奥行きいっぱいに置く
				CalcTransform(drawRect, m_config.depth + PANEL_MARGIN * 2.0f, position, scale);
			}

			// 模様の基準になる角（左下）。ワールド座標のままだと、足場が動いても模様が止まったままになる
			AcquireSolarModel(m_solarPanels).Place(color, drawRect.min, position, scale);
		}


		void StageRenderer::SolarModel::Place(const GlowColor& color, const math::Vec2& patternOrigin, const Vector3& position, const Vector3& scale)
		{
			constants.solar.color = color.ToShaderValue();
			constants.solar.origin = Vector4(patternOrigin.x, patternOrigin.y, 0.0f, 0.0f);
			model.UpdateWorldMatrix(position, Quaternion::Identity, scale);
		}


		void StageRenderer::ResetSolarPool(SolarModelPool& pool, const std::string& modelPath, const char* const psEntryPointFunc)
		{
			pool.models.clear();
			pool.activeCount = 0;
			pool.modelPath = modelPath;
			pool.psEntryPointFunc = psEntryPointFunc;
		}


		StageRenderer::SolarModel& StageRenderer::AcquireSolarModel(SolarModelPool& pool)
		{
			// Model の初期化は重いので、足りなくなったときだけ増やし、毎フレーム使い回す
			if (pool.activeCount >= pool.models.size())
			{
				auto solar = std::make_unique<SolarModel>();
				solar->constants = SolarConstants();

				ModelInitData initData;
				initData.m_tkmFilePath = pool.modelPath.c_str();
				initData.m_fxFilePath = "Assets/shader/solarPanel.fx";
				initData.m_vsEntryPointFunc = "VSMain";
				initData.m_vsSkinEntryPointFunc = "VSMain";
				initData.m_psEntryPointFunc = pool.psEntryPointFunc.c_str();
				initData.m_modelUpAxis = m_config.upAxis;
				initData.m_cullMode = D3D12_CULL_MODE_BACK;
				// メインのレンダーターゲット（RenderingEngine の m_mainRenderTarget）と同じ形式
				initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
				// シェーダーに渡す値（b1）。Draw のたびに中身が GPU に送られる
				initData.m_expandConstantBuffer = &solar->constants;
				initData.m_expandConstantBufferSize = sizeof(SolarConstants);
				// model.fx は t10 のシャドウマップを使うので、ModelRender と同じくつないでおく
				initData.m_expandShaderResoruceView[0] = &RenderingEngine::GetInstance()->GetShadowMapTexture();
				solar->model.Init(initData);

				pool.models.push_back(std::move(solar));
			}
			return *pool.models[pool.activeCount++];
		}


		void StageRenderer::DrawSolarPool(SolarModelPool& pool, const SceneLightData& light)
		{
			// 1つずつ自分の定数バッファを持っているので、ライトの値（カメラの位置など）もそれぞれに写す
			RenderingEngine* renderingEngine = RenderingEngine::GetInstance();
			for (size_t i = 0; i < pool.activeCount; ++i)
			{
				pool.models[i]->constants.light = light;
				renderingEngine->AddRenderObject(pool.models[i]->model);
			}
		}


		void StageRenderer::Reserve(std::vector<std::unique_ptr<Model>>& models, const size_t count, const D3D12_CULL_MODE cullMode, const std::string& modelPath, const ShaderSetting& shader)
		{
			// Model の初期化は重いので、足りない分だけ作り、余った分は描かないだけにする
			// （中身は ModelRender::Init と同じ。シェーダーだけまとまりごとに変えられるようにしている）
			while (models.size() < count)
			{
				auto model = std::make_unique<Model>();

				ModelInitData initData;
				initData.m_tkmFilePath = modelPath.c_str();
				initData.m_fxFilePath = shader.fxFilePath.c_str();
				initData.m_vsEntryPointFunc = "VSMain";
				initData.m_vsSkinEntryPointFunc = "VSMain";
				initData.m_psEntryPointFunc = shader.psEntryPointFunc.c_str();
				initData.m_modelUpAxis = m_config.upAxis;
				initData.m_cullMode = cullMode;
				// メインのレンダーターゲット（RenderingEngine の m_mainRenderTarget）と同じ形式
				initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
				// シェーダーに渡す値（b1）。Draw のたびに中身が GPU に送られる
				initData.m_expandConstantBuffer = shader.constants;
				initData.m_expandConstantBufferSize = shader.constantsSize;
				// model.fx は t10 のシャドウマップを使うので、ModelRender と同じくつないでおく
				initData.m_expandShaderResoruceView[0] = &RenderingEngine::GetInstance()->GetShadowMapTexture();
				model->Init(initData);

				models.push_back(std::move(model));
			}
		}
	}
}
