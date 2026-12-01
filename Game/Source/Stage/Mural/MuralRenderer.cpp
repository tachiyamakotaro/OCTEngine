/**
 * @file MuralRenderer.cpp
 * @brief 壁画（Mural）を描く
 */
#include "stdafx.h"
#include "MuralRenderer.h"

#include "Source/Stage/Gimmick/Mural.h"
#include "Source/Stage/Stage.h"


namespace
{
	/** 壁に使うモデル（地形と同じ箱。テクスチャは地形と同じ rock.DDS。原点は底面の中心） */
	const char* const MODEL_PATH = "Assets/modelData/Box.tkm";
	/** モデルの元の大きさ（1辺） */
	constexpr float MODEL_SIZE = 100.0f;
	/** シェーダー */
	const char* const SHADER_PATH = "Assets/shader/mural.fx";
	/** ピクセルシェーダーの関数名 */
	const char* const PS_ENTRY = "PSMainMural";
	/** 画像を渡す拡張 SRV の番号（0 はシャドウマップ。番号 + 10 がシェーダーのレジスタ → t11） */
	constexpr int MURAL_TEXTURE_SRV_SLOT = 1;


	/** "Assets/..." → L"Assets/..."（パスは英数字だけなので、1文字ずつ広げればよい） */
	std::wstring ToWidePath(const std::string& path)
	{
		return std::wstring(path.begin(), path.end());
	}
}


namespace app
{
	namespace stage
	{
		void MuralRenderer::Init(const MuralParameter& parameter)
		{
			m_parameter = parameter;
			m_initialParameter = parameter;
			m_pools.clear();
			m_count = 0;
			m_isInited = true;
		}


		void MuralRenderer::Update(const Stage& stage)
		{
			if (!m_isInited)
			{
				return;
			}
			m_count = 0;
			for (auto& pool : m_pools)
			{
				pool.second->activeCount = 0;
			}
			if (!m_parameter.isVisible)
			{
				return;
			}
			for (const Mural& mural : stage.GetGimmicks().View<Mural>())
			{
				Put(mural);
			}
		}


		void MuralRenderer::Draw(RenderContext& rc)
		{
			// 壁画は1枚ずつ自分の定数バッファを持っているので、ライトの値（カメラの位置など）もそれぞれに写す
			const SceneLightData& light = SceneLight::GetInstance()->GetSceneLight();
			RenderingEngine* renderingEngine = RenderingEngine::GetInstance();
			for (auto& pool : m_pools)
			{
				TexturePool& p = *pool.second;
				for (size_t i = 0; i < p.activeCount; ++i)
				{
					p.models[i]->constants.light = light;
					renderingEngine->AddRenderObject(p.models[i]->model);
				}
			}
		}


		size_t MuralRenderer::GetMissingTextureCount() const
		{
			size_t count = 0;
			for (const auto& pool : m_pools)
			{
				if (!pool.second->HasTexture())
				{
					++count;
				}
			}
			return count;
		}


		void MuralRenderer::Put(const Mural& mural)
		{
			const math::Rect& rect = mural.rect;
			const MuralPlacement& placement = m_parameter.placement;
			// 大きさがない壁は置かない
			if (rect.Width() <= 0.0f || rect.Height() <= 0.0f || placement.thickness <= 0.0f)
			{
				return;
			}
			TexturePool& pool = AcquirePool(mural.texture);
			// 画像が読めなかった壁画は描かない（形のわからない四角い壁が出ないように。数は ImGui に出す）
			if (!pool.HasTexture())
			{
				return;
			}

			// モデルの原点は底面の中心なので、下の端に置く
			const Vector3 position((rect.min.x + rect.max.x) * 0.5f, rect.min.y, placement.z);
			const Vector3 scale(rect.Width() / MODEL_SIZE, rect.Height() / MODEL_SIZE, placement.thickness / MODEL_SIZE);

			MuralModel& model = AcquireModel(pool);
			model.constants.mural = MakeValues(rect);
			model.model.UpdateWorldMatrix(position, Quaternion::Identity, scale);
			++m_count;
		}


		MuralRenderer::TexturePool& MuralRenderer::AcquirePool(const std::string& texturePath)
		{
			auto found = m_pools.find(texturePath);
			if (found != m_pools.end())
			{
				return *found->second;
			}
			// 初めての画像：読み込んでおく（読めなくても、まとまりは作る。毎フレーム読み直さないように）
			auto pool = std::make_unique<TexturePool>();
			pool->texture = std::make_unique<Texture>();
			pool->texture->InitFromDDSFile(ToWidePath(texturePath).c_str());
			TexturePool& ref = *pool;
			m_pools.emplace(texturePath, std::move(pool));
			return ref;
		}


		MuralRenderer::MuralModel& MuralRenderer::AcquireModel(TexturePool& pool)
		{
			// Model の初期化は重いので、足りなくなったときだけ増やし、毎フレーム使い回す
			if (pool.activeCount >= pool.models.size())
			{
				auto mural = std::make_unique<MuralModel>();
				mural->constants = Constants();

				ModelInitData initData;
				initData.m_tkmFilePath = MODEL_PATH;
				initData.m_fxFilePath = SHADER_PATH;
				initData.m_vsEntryPointFunc = "VSMain";
				initData.m_vsSkinEntryPointFunc = "VSMain";
				initData.m_psEntryPointFunc = PS_ENTRY;
				// Box.tkm と同じ Z-up
				initData.m_modelUpAxis = enModelUpAxisZ;
				initData.m_cullMode = D3D12_CULL_MODE_BACK;
				// メインのレンダーターゲット（RenderingEngine の m_mainRenderTarget）と同じ形式
				initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
				// シェーダーに渡す値（b1）。Draw のたびに中身が GPU に送られる
				initData.m_expandConstantBuffer = &mural->constants;
				initData.m_expandConstantBufferSize = sizeof(Constants);
				// model.fx は t10 のシャドウマップを使うので、ModelRender と同じくつないでおく
				initData.m_expandShaderResoruceView[0] = &RenderingEngine::GetInstance()->GetShadowMapTexture();
				// 壁画の画像（t11）
				initData.m_expandShaderResoruceView[MURAL_TEXTURE_SRV_SLOT] = pool.texture.get();
				mural->model.Init(initData);

				pool.models.push_back(std::move(mural));
			}
			return *pool.models[pool.activeCount++];
		}


		MuralRenderer::MuralValues MuralRenderer::MakeValues(const math::Rect& rect) const
		{
			MuralValues values;
			const MuralWallStyle& wall = m_parameter.wall;
			const MuralChalkStyle& chalk = m_parameter.chalk;
			values.rect = Vector4(rect.min.x, rect.min.y, rect.max.x, rect.max.y);
			values.stone = Vector4(wall.stoneTextureWorldSize, wall.brightness, wall.edgeDarkness, 0.0f);
			values.chalk = Vector4(chalk.color[0], chalk.color[1], chalk.color[2], chalk.opacity);
			values.glow = Vector4(chalk.glow, 0.0f, 0.0f, 0.0f);
			return values;
		}
	}
}
