/**
 * @file ReplayIndicatorUI.cpp
 * @brief リプレイの再生中に出す「● リプレイ中」の表示
 */
#include "stdafx.h"
#include "ReplayIndicatorUI.h"
#include <cmath>


namespace
{
	// ---- 画像 ----
	const char* const PLATE_PATH = "Assets/sprite/fade.dds";
	const char* const DOT_PATH = "Assets/sprite/replay/replay_dot.dds";
	const char* const TEXT_PATH = "Assets/sprite/replay/replay_text.dds";
	/** 画像の元の大きさ（ピクセル。縦横比を出すため） */
	constexpr float DOT_PIXEL_SIZE = 64.0f;
	constexpr float TEXT_PIXEL_W = 512.0f, TEXT_PIXEL_H = 128.0f;

	// ---- 置く場所（画面の真ん中が原点、上が +Y。画面は 1920x1080）----
	/** 板の大きさ */
	constexpr float PLATE_W = 330.0f;
	constexpr float PLATE_H = 76.0f;
	/** 板の真ん中（画面の左上から少し内側） */
	constexpr float PLATE_X = -960.0f + 40.0f + PLATE_W * 0.5f;
	constexpr float PLATE_Y = 540.0f - 40.0f - PLATE_H * 0.5f;
	/** 赤い丸の大きさと場所（板の左寄り） */
	constexpr float DOT_SIZE = 30.0f;
	constexpr float DOT_X = PLATE_X - PLATE_W * 0.5f + 42.0f;
	/** 文字の高さと場所（丸の右） */
	constexpr float TEXT_HEIGHT = 60.0f;
	constexpr float TEXT_X = DOT_X + 150.0f;

	// ---- 色・点滅 ----
	/** 板の色（黒の半透明。fade.dds にかけて黒くする） */
	const Vector4 PLATE_COLOR(0.0f, 0.0f, 0.0f, 0.5f);
	/** 点滅の1周の時間（秒） */
	constexpr float BLINK_PERIOD = 1.2f;
	/** 点滅でいちばん薄くなったときの濃さ */
	constexpr float BLINK_MIN_ALPHA = 0.25f;
	/** 円周率の2倍 */
	constexpr float TWO_PI = 6.28318530718f;
}


namespace app
{
	namespace ui
	{
		ReplayIndicatorUI::ReplayIndicatorUI()
			: m_plate()
			, m_dot()
			, m_text()
			, m_isVisible(false)
			, m_blinkTimer(0.0f)
		{}


		void ReplayIndicatorUI::Init()
		{
			// fade.dds は縦横比を使わないので、表示したい大きさをそのまま渡す
			m_plate.Init(PLATE_PATH, PLATE_W, PLATE_H, PLATE_H);
			m_dot.Init(DOT_PATH, DOT_PIXEL_SIZE, DOT_PIXEL_SIZE, DOT_SIZE);
			// 文字は縁を付けて、明るい背景の上でも読めるようにする（メニューの文字と同じ縁）
			m_text.InitWithOutline(TEXT_PATH, TEXT_PIXEL_W, TEXT_PIXEL_H, TEXT_HEIGHT);
			m_isVisible = false;
			m_blinkTimer = 0.0f;
		}


		void ReplayIndicatorUI::Update(const bool isReplaying, const float deltaTime)
		{
			m_isVisible = isReplaying;
			if (!m_isVisible)
			{
				m_blinkTimer = 0.0f;
				return;
			}

			// 赤い丸の点滅（cos で、濃い → 薄い → 濃い をなめらかにくり返す）
			m_blinkTimer = std::fmod(m_blinkTimer + deltaTime, BLINK_PERIOD);
			const float wave = 0.5f + 0.5f * std::cos(TWO_PI * m_blinkTimer / BLINK_PERIOD);
			const float dotAlpha = BLINK_MIN_ALPHA + (1.0f - BLINK_MIN_ALPHA) * wave;

			m_plate.Place(PLATE_X, PLATE_Y, 1.0f, PLATE_COLOR);
			m_dot.Place(DOT_X, PLATE_Y, 1.0f, Vector4(1.0f, 1.0f, 1.0f, dotAlpha));
			m_text.Place(TEXT_X, PLATE_Y, 1.0f, menu_color::White);
		}


		void ReplayIndicatorUI::Render(RenderContext& rc)
		{
			if (!m_isVisible)
			{
				return;
			}
			m_plate.Draw(rc);
			m_dot.Draw(rc);
			m_text.Draw(rc);
		}
	}
}
