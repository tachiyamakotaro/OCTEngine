/**
 * @file StageRenderer.h
 * @brief ステージの地形をモデルで描く
 * @details 今あるアセットは「黄色い床」（ground.tkm：50000×50000 の平らな板）だけなので、
 *          それを各ブロックの上面に、ブロックの幅 × 奥行きに縮めて置いている。
 *          奥の鏡があるときは、鏡に映った床も描く（鏡の面で反転したコピーを置く）。
 *
 *          立方体のモデルができたら、Config の modelPath / modelSize / isPlane を変えれば
 *          ブロック全体（前面・側面込み）を描けるようになる。
 *          動く床・動く壁（MovingBlock）は、どれが動くのかわかるように、本体とソーラーパネルの色を、たまった電気の量で変えていく。
 *            本体   … Config の bodyEmptyColor → bodyFullColor（緑茶色 → 黄色）
 *            パネル … Config の panelEmptyColor → panelFullColor（黒 → 白。満タンに近いほどセルが光る）
 *          色を変えたいときは Config の色を変えるだけでよい（ImGui の「Solar Color」でも変えられる）。
 *          パネルはセルが並んだ模様をシェーダーで描く（シェーダーは Assets/shader/solarPanel.fx）。
 *          扉・光・反射鏡などはまだ StageDebugOverlay で描いている。
 *
 *          地形ブロックは石積みの遺跡に見えるよう、テクスチャをブロックの大きさに合わせて伸ばすのではなく、
 *          ワールド座標から UV を作って同じ大きさの石が並ぶようにしている（シェーダーは Assets/shader/stage.fx）。
 *          石の大きさは Config の stoneTextureWorldSize（テクスチャ1枚ぶんのワールドの長さ）で変えられる。
 *          ModelRender は model.fx 固定なので、地形ブロックも Model を直接持っている（ソーラーパネルと同じ作り）。
 */
#pragma once
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
#include "Source/Core/Math/Rect.h"
#include "Source/Stage/Goal/GoalParameter.h"


namespace app
{
	namespace stage
	{
		class Stage;
		class MovingBlock;
		struct BackMirror;


		/**
		 * @brief ステージの地形を描く
		 */
		class StageRenderer
		{
		public:
			/**
			 * @brief 使うモデルの設定
			 */
			struct Config
			{
				/** モデルのパス */
				std::string modelPath = "Assets/modelData/ground.tkm";
				/** 動く床・動く壁のモデルのパス（modelPath と同じ形・大きさ・原点。テクスチャの色は使わず、石の凹凸の明暗だけ使う） */
				std::string movingBlockModelPath = "Assets/modelData/moving_block.tkm";
				/** ソーラーパネルのモデルのパス（modelPath と同じ形・大きさ・原点。テクスチャは真っ白で、模様はシェーダーで描く） */
				std::string solarPanelModelPath = "Assets/modelData/solar_panel.tkm";
				/** 動く床・動く壁の本体の色（電気が空のとき。緑茶のような、緑がかった濃い黄色。本体は光らないので glow は使わない） */
				GlowColor bodyEmptyColor = { { 0.42f, 0.45f, 0.12f }, 0.0f };
				/** 動く床・動く壁の本体の色（電気が満タンのとき。黄色。たまった量に合わせて bodyEmptyColor からこの色に変わっていく） */
				GlowColor bodyFullColor = { { 1.0f, 0.85f, 0.10f }, 0.0f };
				/** ソーラーパネルのセルの色（電気が空のとき。黒。glow = セルが自分で光る強さ） */
				GlowColor panelEmptyColor = { { 0.02f, 0.02f, 0.025f }, 0.0f };
				/** ソーラーパネルのセルの色（電気が満タンのとき。白。黒 → 灰色 → 白と変わっていき、満タンに近いほど光る） */
				GlowColor panelFullColor = { { 0.95f, 0.97f, 1.0f }, 0.6f };
				/** モデルの上方向（ground.tkm は Z-up） */
				EnModelUpAxis upAxis = enModelUpAxisZ;
				/** モデルの元の大きさ（X:幅 / Y:高さ / Z:奥行き。板なら高さは使わない） */
				Vector3 modelSize = Vector3(50000.0f, 1.0f, 50000.0f);
				/** 平らな板か（true なら上面だけ置く。false なら箱として拡大する） */
				bool isPlane = true;
				/** 箱の原点が底面の中心か（false なら箱の中心） */
				bool isPivotAtBottom = false;
				/** ステージの奥行き（Z方向の厚み） */
				float depth = 300.0f;
				/** 影を受けるか */
				bool isShadowReceiver = true;
				/** 地形ブロックのシェーダー（ワールド座標から UV を作り、石の大きさをそろえる） */
				std::string blockFxFilePath = "Assets/shader/stage.fx";
				/**
				 * 地形ブロックのテクスチャ1枚ぶんのワールドの長さ（小さいほど石が小さく、たくさん並ぶ）
				 * rock.DDS は石が4段なので、200 なら1段がおよそ 50。ブロックの高さが 100 の倍数なら、上の端が石の継ぎ目にそろう
				 */
				float stoneTextureWorldSize = 200.0f;
			};


		public:
			/**
			 * @brief 初期化（モデルの設定を決める）
			 */
			void Init(const Config& config);
			/**
			 * @brief ステージに合わせてモデルの数・位置・大きさを更新する（毎フレーム）
			 * @details エディタでブロックを足したり動かしたりしても、そのまま追従する
			 */
			void Update(const Stage& stage);
			/**
			 * @brief 描く
			 */
			void Draw(RenderContext& rc);
			/**
			 * @brief 設定を取得（ImGui での調整用）
			 */
			inline Config& GetConfig() { return m_config; }


		public:
			StageRenderer() = default;
			// Model を持っている（Model は m_stoneConstants の場所を覚えている）のでコピー禁止
			StageRenderer(const StageRenderer&) = delete;
			StageRenderer& operator=(const StageRenderer&) = delete;


		private:
			/**
			 * @brief まとまりのモデルを描くシェーダーと、シェーダーに渡す値
			 */
			struct ShaderSetting
			{
				/** シェーダーのファイル */
				std::string fxFilePath = "Assets/shader/model.fx";
				/** ピクセルシェーダーの関数名 */
				std::string psEntryPointFunc = "PSMain";
				/** シェーダーに渡す値（b1）。Model がこの場所を覚えていて、描くたびに GPU に送る */
				void* constants = nullptr;
				/** シェーダーに渡す値の大きさ */
				int constantsSize = 0;
			};
			/**
			 * @brief 同じモデルで描く物のまとまり（地形ブロック）
			 */
			struct ModelGroup
			{
				/** 使うシェーダー（地形ブロックは stage.fx） */
				ShaderSetting shader;
				/** 今フレーム描く範囲（毎回メモリ確保しないよう持っておく） */
				std::vector<math::Rect> rects;
				/** モデル（範囲の数だけ使う） */
				std::vector<std::unique_ptr<Model>> models;
				/** 鏡に映ったモデル（範囲の数だけ使う） */
				std::vector<std::unique_ptr<Model>> reflectionModels;
				/** 今フレーム描くモデルの数 */
				size_t activeCount = 0;
				/** 今フレーム描く鏡に映ったモデルの数 */
				size_t activeReflectionCount = 0;
			};


			/** SceneLight のライトの構造体（private な型なので、GetSceneLight の戻り値から型を取る） */
			using SceneLightData = std::remove_reference_t<decltype(SceneLight::GetInstance()->GetSceneLight())>;
			static_assert(sizeof(SceneLightData) % 16 == 0, "SceneLight の構造体の大きさが 16 の倍数でないと、HLSL とずれる");
			/**
			 * @brief ソーラーの色で描く物のシェーダーに渡す値（solarPanel.fx の MODEL_CB_EXTRA と同じ並び）
			 */
			struct SolarValues
			{
				/** rgb = 今の色（たまった量で、空の色 → 満タンの色）, a = パネルのセルが自分で光る強さ */
				Vector4 color;
				/** xyz = パネルの角（模様はここからの距離で作るので、足場と一緒に模様も動く）, w = 使わない */
				Vector4 origin;
			};
			static_assert(sizeof(SolarValues) == 16 * 2, "SolarValues は float4 が2つ（solarPanel.fx と同じ並び）");
			/**
			 * @brief ソーラーの色で描く物のシェーダーに渡す値（前半は model.fx と同じライトの値、後ろに SolarValues をつなげる）
			 */
			struct SolarConstants
			{
				SceneLightData light;
				SolarValues solar;
			};
			/**
			 * @brief 地形ブロックのシェーダーに渡す値（stage.fx の DirectionLightCb と同じ並び）
			 * @details 前半は model.fx と同じライトの値。その後ろに石積みの値を float4 でつなげる。
			 *          地形ブロックはどれも同じ値なので、全部のブロックで1つを使い回す。
			 */
			struct StoneConstants
			{
				SceneLightData light;
				float texture[4];	// x = テクスチャ1枚ぶんのワールドの長さ, yzw = 使わない
			};
			/**
			 * @brief ソーラーの色で描くモデル1つぶん（足場の本体1つ / パネル1枚）と、そのモデル専用のシェーダーに渡す値
			 * @details 足場ごとにたまった量（色）が違うので、1つずつ自分の定数バッファを持つ（LightBeamRenderer の光と同じ作り）。
			 *          ModelRender は model.fx 固定なので、Model を直接持っている。
			 */
			struct SolarModel
			{
				Model model;
				SolarConstants constants;

				/**
				 * @brief 色を決めて置く
				 * @param color 今の色（GlowColor::Lerp で混ぜた色）
				 * @param patternOrigin パネルの模様の基準になる角（本体では使わない）
				 */
				void Place(const GlowColor& color, const math::Vec2& patternOrigin, const Vector3& position, const Vector3& scale);
			};
			/**
			 * @brief ソーラーの色で描くモデルのまとまり（足場の本体 / パネル）
			 * @details 数が毎フレーム変わるので、足りなくなったときだけ作り、毎フレーム使い回す
			 */
			struct SolarModelPool
			{
				/** 使うモデル */
				std::string modelPath;
				/** solarPanel.fx のピクセルシェーダーの関数名（本体は PSMainSolarBody、パネルは PSMainSolarPanel） */
				std::string psEntryPointFunc;
				/** モデル（unique_ptr なので、増えても constants の場所は変わらない。Model はこの場所を覚えている） */
				std::vector<std::unique_ptr<SolarModel>> models;
				/** 今フレーム使っているモデルの数 */
				size_t activeCount = 0;
			};


		private:
			/**
			 * @brief まとまり1つぶんのモデルを、rects に合わせて置く
			 * @param modelPath 使うモデル
			 */
			void UpdateGroup(ModelGroup& group, const std::string& modelPath, const BackMirror& mirror);
			/** @brief まとまり1つぶんを描く */
			void DrawGroup(RenderContext& rc, ModelGroup& group);
			/**
			 * @brief 矩形1つぶんのモデルを置く
			 * @param isReflected 鏡に映った像として置くか
			 * @param planeZ 鏡の面のZ座標
			 */
			void Place(Model& model, const math::Rect& rect, bool isReflected, float planeZ);
			/**
			 * @brief 必要な数だけモデルを用意する
			 * @param models 用意する先
			 * @param cullMode カリング（鏡に映った像は表裏が逆になるので FRONT）
			 * @param modelPath 使うモデル
			 * @param shader 使うシェーダーと、シェーダーに渡す値
			 */
			void Reserve(std::vector<std::unique_ptr<Model>>& models, size_t count, D3D12_CULL_MODE cullMode, const std::string& modelPath, const ShaderSetting& shader);
			/** @brief 矩形の大きさに合わせた、モデルの位置と拡大率（Place と同じ計算） */
			void CalcTransform(const math::Rect& rect, float depth, Vector3& outPosition, Vector3& outScale) const;
			/**
			 * @brief 動く床・動く壁を1つ置く（本体と、付いているパネル）
			 * @details 色は、たまった量（MovingBlock::GetPanelBrightness）で Config の空の色 → 満タンの色を混ぜた色（本体とパネルで別の色）
			 */
			void PlaceSolarBlock(const MovingBlock& block);
			/**
			 * @brief 動く床・動く壁の本体を置く
			 * @param blockRect 本体の今の範囲
			 * @param color 今の色
			 */
			void PlaceSolarBody(const math::Rect& blockRect, const GlowColor& color);
			/**
			 * @brief ソーラーパネルを1枚置く
			 * @param panelRect パネルの範囲
			 * @param color 今の色
			 * @param isFront 手前の面に貼る薄い板にするか（false なら、奥行きいっぱいの帯）
			 */
			void PlacePanel(const math::Rect& panelRect, const GlowColor& color, bool isFront);
			/** @brief まとまりを空にして、使うモデルとシェーダーを決める */
			static void ResetSolarPool(SolarModelPool& pool, const std::string& modelPath, const char* psEntryPointFunc);
			/** @brief まとまりからモデルを1つ取り出す（足りなければ作る） */
			SolarModel& AcquireSolarModel(SolarModelPool& pool);
			/** @brief まとまりの今フレーム使っているモデルを描く */
			static void DrawSolarPool(SolarModelPool& pool, const SceneLightData& light);


		private:
			/** 設定 */
			Config m_config;
			/** 地形ブロック */
			ModelGroup m_blocks;
			/** 地形ブロックのシェーダーに渡す値（全部のブロックで使い回す。Model はこの場所を覚えている） */
			StoneConstants m_stoneConstants;
			/** 動く床・動く壁の本体 */
			SolarModelPool m_solarBodies;
			/** 動く床・動く壁に付いたソーラーパネル */
			SolarModelPool m_solarPanels;
			/** 初期化済みか */
			bool m_isInited = false;
		};
	}
}
