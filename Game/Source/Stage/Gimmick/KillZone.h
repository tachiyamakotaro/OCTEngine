/**
 * @file KillZone.h
 * @brief 死亡判定の範囲（体が触れたら、その場で死ぬ）
 */
#pragma once
#include "RectGimmick.h"


namespace app
{
	namespace stage
	{
		/**
		 * @brief 死亡判定の範囲（当たり判定のない、見えない範囲）
		 * @details 奈落の穴の中に置いて、落ちたらすぐ死んだことにする。
		 *          今までは全ステージ共通の高さ（DebugScene の KILL_Y）まで落ちないと死ななかったので、
		 *          穴が浅いステージでは死ぬまでに時間がかかっていた。
		 *          ・当たり判定・光には関係しない（ぶつからない・光は通り抜ける）
		 *          ・ゲーム中は見えない（エディタの見取り図と、デバッグのオーバーレイにだけ赤く出る）
		 *          ・置き忘れた穴でも、今まで通り KILL_Y まで落ちれば死ぬ
		 */
		class KillZone : public RectGimmick
		{
		public:
			const char* GetTypeName() const override { return "KillZone"; }
			std::unique_ptr<GimmickBase> Clone() const override { return std::make_unique<KillZone>(*this); }

			void DrawEditor(const EditorCanvas& canvas, bool isSelected) const override;
			void DrawInspector(GimmickInspector& inspector) override;


		public:
			/** x, y は左下 */
			KillZone(const char* name, float x, float y, float width, float height);
		};
	}
}
