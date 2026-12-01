/**
 * @file EffectList.cpp
 * @brief ゲームで使うエフェクト（.efk）の一覧
 */
#include "stdafx.h"
#include "EffectList.h"


namespace
{
	/**
	 * エフェクトのファイル（EffectID と並びを合わせる）
	 * テクスチャは .efk の中に書かれた場所から読まれる（Smoke は Assets/effect/Texture/Smoke.png）
	 */
	const char16_t* const EFFECT_FILES[] =
	{
		u"Assets/effect/Mist.efk",	// Smoke
	};
	static_assert(sizeof(EFFECT_FILES) / sizeof(EFFECT_FILES[0]) == static_cast<size_t>(app::effect::EffectID::Num),
		"EFFECT_FILES と EffectID の数が合っていない");
}


namespace app
{
	namespace effect
	{
		void Load(const EffectID id)
		{
			EffectEngine::GetInstance()->ResistEffect(ToNumber(id), EFFECT_FILES[ToNumber(id)]);
		}
	}
}
