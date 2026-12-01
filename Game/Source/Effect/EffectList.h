/**
 * @file EffectList.h
 * @brief ゲームで使うエフェクト（.efk）の一覧
 * @details ・エフェクトの番号とファイルを、ここ1か所だけで決める（番号がぶつかったり、2か所を直したりしないように）。
 *          ・エフェクトを足すときは、EffectID と EffectList.cpp の EFFECT_FILES に1行ずつ足す。
 *          ・使う側は、番号（int）ではなく EffectID で指定する。
 */
#pragma once


namespace app
{
	namespace effect
	{
		/**
		 * @brief エフェクトの種類（値がそのまま EffectEngine の番号になる）
		 * @note EffectList.cpp の EFFECT_FILES と並びを合わせること
		 */
		enum class EffectID : int
		{
			Smoke,	//!< 横に広がりながら薄れていく煙（Mist.efk。霧・湯気・土ぼこり）
			Num
		};


		/**
		 * @brief EffectEngine::ResistEffect / EffectEmitter::Init に渡す番号
		 */
		constexpr int ToNumber(const EffectID id) { return static_cast<int>(id); }


		/**
		 * @brief エフェクトを読み込む（もう読み込まれていれば何もしない）
		 * @details EffectEmitter::Init / MovingEffect::Play より先に必要。
		 *          使う所の Start などで先に読み込んでおくと、最初に出したときに止まらない
		 */
		void Load(EffectID id);
	}
}
