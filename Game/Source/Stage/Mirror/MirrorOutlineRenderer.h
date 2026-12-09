#pragma once
#include "Source/Stage/Mirror/MirrorOutlineParameter.h"
#include <memory>
#include <type_traits>
#include <vector>


/**
 * @file MirrorOutlineRenderer.h
 * @brief 反射鏡のまわりに縁取り（色の付いた線）を描く
 */
namespace app
{
	namespace stage
	{
		class Stage;
		class LightMirror;
		struct MirrorShape;


		/**
		 * @brief 反射鏡の縁取りを描く
		 * @details ・鏡と同じモデル（light_mirror.tkm）を、線の太さの分だけ大きくして同じ所に置き、
		 *            裏側の面だけを1色で描く（表側の面は消す）。
		 *            手前の鏡に隠れない、まわりの細い所だけが見えるので、それが縁取りになる（裏返しの殻で縁取る方法）
		 *          ・鏡と同じ形・同じ傾き（MirrorShape）を使うので、鏡をどう回しても縁取りがずれない
		 *          ・線の太さは画面のピクセルで決める。カメラの映す範囲から「1ピクセルがワールドでどれだけか」を求めて、
		 *            その分だけ大きくする（寄っても引いても同じ太さに見える）
		 *          ・半透明（深度を書かない）で描く。mainRT の α（カメラからの距離）を書き換えないので、
		 *            黒いアウトライン（outline.fx）は縁取りの外側には付かない
		 *          ・暗がりの板より先に登録するので、暗がりの中では暗がりと同じだけ暗くなる
		 *          ・調整用の ImGui は MirrorLookEditor にある（このクラスは ImGui を使わない）
		 */
		class MirrorOutlineRenderer
		{
		public:
			MirrorOutlineRenderer() = default;
			~MirrorOutlineRenderer() = default;
			// Model は定数バッファの場所を覚えているのでコピー禁止
			MirrorOutlineRenderer(const MirrorOutlineRenderer&) = delete;
			MirrorOutlineRenderer& operator=(const MirrorOutlineRenderer&) = delete;

			/**
			 * @brief 初期化（モデルは必要になったときに読み込む）
			 * @param parameter 調整値（ResetParameter で戻る値にもなる）
			 */
			void Init(const MirrorOutlineParameter& parameter = MirrorOutlineParameter());
			/**
			 * @brief 鏡に合わせて縁取りを置く（毎フレーム。鏡の操作とカメラを動かしたあとに呼ぶ）
			 * @param shape 鏡のモデルの形と傾き（GimmickRenderer と同じもの）
			 * @param camera 今のカメラ（線の太さをピクセルからワールドの長さに直すのに使う）
			 * @param isOrtho 平行投影か
			 */
			void Update(const Stage& stage, const MirrorShape& shape, const Camera& camera, bool isOrtho);
			/**
			 * @brief 描く（半透明。ほかの半透明の物のあと、暗がりの前に呼ぶ）
			 */
			void Draw(RenderContext& rc);

			// ---- 調整値 ----
			/** 調整値（書き換え用） */
			MirrorOutlineParameter& GetParameterForEdit() { return m_parameter; }
			/** 調整値を Init で渡された値に戻す */
			void ResetParameter() { m_parameter = m_initialParameter; }

			// ---- 今の状態（確認用） ----
			/** 今フレーム縁取りを付けた鏡の数 */
			size_t GetCount() const { return m_count; }

		private:
			/** SceneLight のライトの構造体（private な型なので、GetSceneLight の戻り値から型を取る） */
			using SceneLightData = std::remove_reference_t<decltype(SceneLight::GetInstance()->GetSceneLight())>;

			/**
			 * @brief シェーダーに渡す値（前半は model.fx と同じライトの値、後ろに線の色をつなげる）
			 * @details 線の色はどの鏡も同じなので、全部のモデルがこの1つを使う
			 */
			struct Constants
			{
				SceneLightData light;
				/** rgb = 線の色（明るさをかけたもの）, a = 濃さ */
				Vector4 color;
			};
			static_assert(sizeof(SceneLightData) % 16 == 0, "SceneLight の構造体の大きさが 16 の倍数でないと、HLSL とずれる");

		private:
			/** この鏡に縁取りを付けるか（回せる・動かせる・固定の、どれに付けるか） */
			bool IsTarget(const LightMirror& mirror) const;
			/** 縁取りを1つ置く */
			void Put(const LightMirror& mirror, const MirrorShape& shape, float widthWorld);
			/** 縁取りのモデルを1つ取り出す（足りなければ作る） */
			Model& Acquire();

		private:
			/** 調整値 */
			MirrorOutlineParameter m_parameter;
			/** Init で渡された調整値（ResetParameter 用） */
			MirrorOutlineParameter m_initialParameter;
			/** シェーダーに渡す値（全部のモデルで同じ） */
			Constants m_constants;
			/** 縁取りのモデル（unique_ptr なので、増えても場所は変わらない） */
			std::vector<std::unique_ptr<Model>> m_models;
			/** 今フレーム使っている数 */
			size_t m_count = 0;
			/** 初期化済みか */
			bool m_isInited = false;
		};
	}
}
