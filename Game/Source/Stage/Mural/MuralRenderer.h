#pragma once
#include "MuralParameter.h"
#include "Source/Core/Math/Rect.h"
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>


/**
 * @file MuralRenderer.h
 * @brief 壁画（Mural）を描く
 */
namespace app
{
	namespace stage
	{
		class Stage;
		class Mural;


		/**
		 * @brief 壁画を描く
		 * @details ・壁画1枚を、地形と同じ箱（Box.tkm。テクスチャは rock.DDS）1つで描く。
		 *            石の模様は地形と同じくワールド座標から UV を作って貼る（地形の石とそろう）。
		 *          ・Mural::texture の画像（DDS）をシェーダー（Assets/shader/mural.fx）が t11 で読み、
		 *            壁の形（崩れた上の端）・白い線・暗い所を決める（画像の中身は Tools/gen_mural_textures.py）。
		 *          ・テクスチャは Model を作るときに決まるので、Model は画像ごとに分けて持ち、
		 *            足りなくなったときだけ作って使い回す（エディタで画像を変えても、前の Model は消さない）。
		 *          ・ImGui は使わない（MuralEditor が持つ）。
		 */
		class MuralRenderer
		{
		public:
			MuralRenderer() = default;
			~MuralRenderer() = default;
			// Model を持っている（Model は定数バッファの場所を覚えている）のでコピー禁止
			MuralRenderer(const MuralRenderer&) = delete;
			MuralRenderer& operator=(const MuralRenderer&) = delete;

			/**
			 * @brief 初期化（モデルとテクスチャは必要になったときに読み込む）
			 * @param parameter 調整値（ResetParameter で戻る値にもなる）
			 */
			void Init(const MuralParameter& parameter = MuralParameter());
			/**
			 * @brief ステージの壁画に合わせて壁を置く（毎フレーム。エディタで動かしても追従する）
			 */
			void Update(const Stage& stage);
			/**
			 * @brief 描く（不透明。背景のあと、地形の前に呼ぶ）
			 */
			void Draw(RenderContext& rc);

			// ---- 調整値 ----
			/** 調整値 */
			const MuralParameter& GetParameter() const { return m_parameter; }
			/** 調整値（書き換え用） */
			MuralParameter& GetParameterForEdit() { return m_parameter; }
			/** 調整値を Init で渡された値に戻す */
			void ResetParameter() { m_parameter = m_initialParameter; }

			// ---- 今の状態（確認用） ----
			/** 今フレーム置いた壁画の数 */
			size_t GetCount() const { return m_count; }
			/** 読めなかった画像の数（パスの打ち間違いなど） */
			size_t GetMissingTextureCount() const;

		private:
			/** SceneLight のライトの構造体（private な型なので、GetSceneLight の戻り値から型を取る） */
			using SceneLightData = std::remove_reference_t<decltype(SceneLight::GetInstance()->GetSceneLight())>;

			/**
			 * @brief シェーダーに渡す壁画の値（mural.fx の MODEL_CB_EXTRA と同じ並び）
			 */
			struct MuralValues
			{
				/** xy = 壁の左下, zw = 壁の右上（ワールド） */
				Vector4 rect;
				/** x = 石のテクスチャ1枚ぶんの長さ, y = 壁の明るさ, z = 崩れた端・ひびの暗さ */
				Vector4 stone;
				/** rgb = 線の色, a = 線の濃さ */
				Vector4 chalk;
				/** x = 線が自分で光る強さ */
				Vector4 glow;
			};
			/**
			 * @brief シェーダーに渡す値（model.fx の DirectionLightCb の後ろに壁画の値をつなげる）
			 */
			struct Constants
			{
				SceneLightData light;
				MuralValues mural;
			};
			static_assert(sizeof(SceneLightData) % 16 == 0, "SceneLight の構造体の大きさが 16 の倍数でないと、HLSL とずれる");

			/**
			 * @brief 壁画1枚ぶんのモデルと、そのモデル専用のシェーダーに渡す値
			 */
			struct MuralModel
			{
				Model model;
				Constants constants;
			};

			/**
			 * @brief 同じ画像を使う壁画のモデルのまとまり
			 */
			struct TexturePool
			{
				/** 画像（読めなかったら IsValid() が false） */
				std::unique_ptr<Texture> texture;
				/** モデル（足りなくなったときだけ増やす） */
				std::vector<std::unique_ptr<MuralModel>> models;
				/** 今フレーム使っている数 */
				size_t activeCount = 0;

				/** 画像が読めたか */
				bool HasTexture() const { return texture != nullptr && texture->IsValid(); }
			};

			/** 壁画1枚を置く */
			void Put(const Mural& mural);
			/** 画像のまとまりを取り出す（初めての画像なら読み込む） */
			TexturePool& AcquirePool(const std::string& texturePath);
			/** まとまりからモデルを1つ取り出す（足りなければ作る） */
			MuralModel& AcquireModel(TexturePool& pool);
			/** シェーダーに渡す壁画の値 */
			MuralValues MakeValues(const math::Rect& rect) const;

		private:
			/** 調整値 */
			MuralParameter m_parameter;
			/** Init で渡された調整値（ResetParameter で戻す） */
			MuralParameter m_initialParameter;
			/** 画像のパス → その画像を使う壁画のモデル（unique_ptr なので、増えても Constants の場所は変わらない） */
			std::map<std::string, std::unique_ptr<TexturePool>> m_pools;
			/** 今フレーム置いた壁画の数 */
			size_t m_count = 0;
			/** 初期化済みか */
			bool m_isInited = false;
		};
	}
}
