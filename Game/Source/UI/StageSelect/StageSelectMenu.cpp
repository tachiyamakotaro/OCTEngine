/**
 * @file StageSelectMenu.cpp
 * @brief ステージセレクト画面
 */
#include "stdafx.h"
#include "StageSelectMenu.h"
#include "Source/Core/Math/MathUtil.h"
#include "Source/Sound/SoundManager.h"
#include "Source/Stage/StageCatalog.h"
#include "Source/UI/Animation/UIAnimationPreset.h"
#include "Source/UI/MenuInput.h"
#include <cmath>


namespace
{
	// ---- 画像（パスと元の大きさ） ----
	/** 見出し「STAGE SELECT」（白い文字。Tools/stage_select_image/make_stage_select_sprites.py で作った） */
	const char* const TITLE_PATH = "Assets/sprite/stage_select/title.dds";
	constexpr float TITLE_PIXEL_W = 2873.0f;
	constexpr float TITLE_PIXEL_H = 316.0f;
	/** 今どこを選んでいるかの印（白い四角。45 度回してひし形にする） */
	const char* const MARK_PATH = "Assets/sprite/title/block.dds";
	/** 十字キーの左・右の絵（128 x 128。Tools/prompt_image/make_dpad_sprites.py で作った） */
	const char* const DPAD_LEFT_PATH = "Assets/sprite/prompt/dpad_left.dds";
	const char* const DPAD_RIGHT_PATH = "Assets/sprite/prompt/dpad_right.dds";
	constexpr float DPAD_PIXEL_SIZE = 128.0f;

	// ---- 配置（画面の真ん中が原点、上が +Y。画面は 1920x1080） ----
	/**
	 * ウィンドウ（真ん中・幅と高さ・見出しの帯の高さ）
	 * 横に流れる札の、真ん中から2枚ずつ（と、消えかけの3枚目）が収まる幅
	 */
	const app::ui::MenuWindowShape WINDOW_SHAPE = { Vector2(0.0f, 70.0f), Vector2(1790.0f, 800.0f), 130.0f };
	/** 見出し（帯の真ん中に置く） */
	constexpr float TITLE_HEIGHT = 80.0f;
	/** 真ん中の札の真ん中の高さ（帯の下の真ん中から少し上。下にひし形を置くため） */
	const float CARD_Y = WINDOW_SHAPE.GetBodyCenterY() + 35.0f;
	/** 今どこを選んでいるかのひし形（ウィンドウの下の端の少し上） */
	const float STAGE_MARK_Y = WINDOW_SHAPE.GetBodyCenterY() - 250.0f;
	constexpr float STAGE_MARK_SPACING = 34.0f;
	constexpr float STAGE_MARK_SIZE = 14.0f;
	constexpr float STAGE_MARK_SIZE_CURRENT = 24.0f;
	/** 十字キーの絵（ひし形の列の両わき。前の LB / RB と同じ所） */
	constexpr float DPAD_SIZE = 60.0f;
	constexpr float DPAD_GAP = 50.0f;

	// ---- 見た目 ----
	/** 選んでいる札が脈打つ大きさ・速さ（1秒に何回） */
	constexpr float PULSE_SCALE = 0.02f;
	constexpr float PULSE_SPEED = 0.8f;
	/** 今ではないひし形の色 */
	const Vector4 STAGE_MARK_COLOR_OTHER(0.45f, 0.45f, 0.50f, 1.0f);


	// ---- 長押し ----
	/**
	 * 左右を押したままにしたときの速さ
	 * 押した瞬間に1つ → 0.4 秒後から 0.22 秒ごと → 1.5 秒かけて 0.06 秒ごとまで速くなる
	 */
	app::input::HoldRepeatSetting MakeMoveRepeatSetting()
	{
		app::input::HoldRepeatSetting setting;
		setting.firstDelay = 0.4f;
		setting.startInterval = 0.22f;
		setting.minInterval = 0.06f;
		setting.accelerateTime = 1.5f;
		return setting;
	}
}


namespace app
{
	namespace ui
	{
		StageSelectMenu::StageSelectMenu()
			: m_cursor(stage::STAGE_COUNT)
			, m_carousel(Vector2(WINDOW_SHAPE.center.x, CARD_Y), stage::STAGE_COUNT)
			, m_timer(0.0f)
			, m_moveRepeater(MakeMoveRepeatSetting())
			, m_leftPress(ui_animation_preset::ButtonPress())
			, m_rightPress(ui_animation_preset::ButtonPress())
		{}


		StageSelectMenu::~StageSelectMenu()
		{}


		void StageSelectMenu::Init()
		{
			m_window.Init(WINDOW_SHAPE);
			// 見出しの文字には縁を付ける
			m_title.InitWithOutline(TITLE_PATH, TITLE_PIXEL_W, TITLE_PIXEL_H, TITLE_HEIGHT);

			// 札はステージの数だけ（StageCatalog の表を足す・減らすと、ここで作る数も変わる）
			m_cards.clear();
			m_cards.reserve(stage::STAGE_COUNT);
			for (int i = 0; i < stage::STAGE_COUNT; ++i)
			{
				auto card = std::make_unique<StageCard>();
				card->Init(i);
				m_cards.push_back(std::move(card));
			}

			// ひし形もステージの数だけ（大きさは今のステージかどうかで変えるので、Place で拡大率をかける）
			m_stageMarks.clear();
			for (int i = 0; i < stage::STAGE_COUNT; ++i)
			{
				auto mark = std::make_unique<UISprite>();
				mark->Init(MARK_PATH, 64.0f, 64.0f, STAGE_MARK_SIZE);
				m_stageMarks.push_back(std::move(mark));
			}

			m_dpadLeft.Init(DPAD_LEFT_PATH, DPAD_PIXEL_SIZE, DPAD_PIXEL_SIZE, DPAD_SIZE);
			m_dpadRight.Init(DPAD_RIGHT_PATH, DPAD_PIXEL_SIZE, DPAD_PIXEL_SIZE, DPAD_SIZE);
			m_guide.Init(MenuGuideButtons::OkAndBack);
			m_popup.Hide();
		}


		void StageSelectMenu::Open(const int initialStage)
		{
			m_cursor.Select(initialStage);
			// 開いたときは、すべらせずに選んでいる札を真ん中に
			m_carousel.SnapTo(m_cursor.GetSelectedStage());
			m_timer = 0.0f;
			// 開いた瞬間に押したままの左右には、一度はなすまで反応しない
			m_moveRepeater.Reset();
			m_leftPress.Finish();
			m_rightPress.Finish();
			// START の中で A を押して開くので、案内の Ⓐ はポンとした続きから始める
			// （START の中の案内はすぐ消えて、同じ場所にこちらの案内が出るので、押した Ⓐ のポンが途中で切れないように）
			m_guide.PressOk();
			m_popup.Open();
			UpdateVisual();
		}


		void StageSelectMenu::Close()
		{
			m_popup.Close();
		}


		void StageSelectMenu::Hide()
		{
			m_popup.Hide();
		}


		void StageSelectMenu::Animate()
		{
			m_popup.Update();
			// 案内の Ⓐ / Ⓑ のポンも進める（閉じている途中も）
			m_guide.Update();
			if (m_popup.IsVisible())
			{
				UpdateVisual();
			}
		}


		StageSelectMenu::Result StageSelectMenu::Update(const MenuInput& input)
		{
			const float deltaTime = g_gameTime->GetFrameDeltaTime();
			m_timer += deltaTime;
			m_leftPress.Update();
			m_rightPress.Update();

			// 左右で1つずつ（押したままなら、くり返し動いて、だんだん速くなる）
			bool isMoved = false;
			if (const std::optional<MenuDirection> direction = m_moveRepeater.Update(input.GetHeldHorizontal(), deltaTime))
			{
				const bool isLeft = *direction == MenuDirection::Left;
				const int step = isLeft ? -1 : 1;
				if (m_moveRepeater.IsRepeating())
				{
					// 押し続けて流れているときは、STAGE 1 と FINAL で止める
					// （反対側へ回り込むのは、一度はなして倒し直したときだけ。倒し直したあとは、また流れ続ける）
					isMoved = m_cursor.MoveWithinEnds(step);
					if (!isMoved)
					{
						m_moveRepeater.WaitForRelease();
					}
				}
				else
				{
					// 押した瞬間は、端なら反対側へ回り込む
					isMoved = m_cursor.Move(step);
				}
				if (isMoved)
				{
					// 動いた向きの十字キーの絵をポンとさせる
					(isLeft ? m_leftPress : m_rightPress).Play();
				}
			}
			if (isMoved)
			{
				m_timer = 0.0f;
				SoundManager::Get().PlaySE(enSoundKind_CursorMove);
			}

			if (input.IsDecide())
			{
				SoundManager::Get().PlaySE(enSoundKind_ButtonEnter);
				// 押したことが分かるように、案内の Ⓐ をポンとさせる
				m_guide.PressOk();
				return Result::Decide;
			}
			if (input.IsCancel())
			{
				SoundManager::Get().PlaySE(enSoundKind_ButtonBack);
				m_guide.PressBack();
				return Result::Cancel;
			}

			// 選んでいる札が真ん中に来るように、列を少しずつ流す
			m_carousel.Update(m_cursor.GetSelectedStage());
			UpdateVisual();
			return Result::None;
		}


		void StageSelectMenu::Render(RenderContext& rc)
		{
			if (!m_popup.IsVisible())
			{
				return;
			}
			// ウィンドウ → 中身 → 案内の順
			m_window.Draw(rc);
			m_title.Draw(rc);

			// 見えている札だけ描く。選んでいる札は最後（ほかの札より手前）
			const int selected = m_cursor.GetSelectedStage();
			for (int i = 0; i < static_cast<int>(m_cards.size()); ++i)
			{
				if (i != selected && m_carousel.IsVisible(i))
				{
					m_cards[i]->Draw(rc);
				}
			}
			m_cards[selected]->Draw(rc);

			for (auto& mark : m_stageMarks)
			{
				mark->Draw(rc);
			}
			m_dpadLeft.Draw(rc);
			m_dpadRight.Draw(rc);

			m_guide.Draw(rc);
		}


		void StageSelectMenu::UpdateVisual()
		{
			// ウィンドウの真ん中を中心に、出し入れの拡大率・濃さをかける
			const UIGroupTransform group = m_popup.MakeTransform(WINDOW_SHAPE.center);
			m_window.Place(group);
			// 見出しはウィンドウの帯の真ん中
			m_title.Place(WINDOW_SHAPE.center.x, WINDOW_SHAPE.GetHeaderCenterY(), 1.0f, menu_color::Selected, 0.0f, group);
			PlaceCards(group);
			PlaceStageMarks(group);
			PlaceDirectionIcons(group);
			// 案内は拡大縮小しない。開くときははじめから出ていて、閉じるときだけ薄くなる
			// （START の中 ⇔ ステージセレクトを行き来しても、同じ場所の案内が動いたりちらついたりしないように）
			m_guide.Place(m_popup.MakeFadeOutOnlyTransform(WINDOW_SHAPE.center));
		}


		void StageSelectMenu::PlaceCards(const UIGroupTransform& group)
		{
			const int selected = m_cursor.GetSelectedStage();
			for (int i = 0; i < static_cast<int>(m_cards.size()); ++i)
			{
				// 横に流れる並べ方で決めた位置・大きさ・濃さに、ウィンドウの拡大率・濃さをかける
				StageCardPose pose = m_carousel.GetPose(i);
				pose.center = group.ApplyPosition(pose.center);
				pose.scale = group.ApplyScale(pose.scale);
				pose.alpha *= group.alpha;
				if (i != selected)
				{
					m_cards[i]->PlaceNormal(pose);
					continue;
				}
				// 選んでいる札はゆっくり脈打つ
				pose.scale += group.ApplyScale(PULSE_SCALE * std::sin(m_timer * PULSE_SPEED * 2.0f * math::PI));
				m_cards[i]->PlaceSelected(pose);
			}
		}


		void StageSelectMenu::PlaceStageMarks(const UIGroupTransform& group)
		{
			// 横に並べて、全体をウィンドウの真ん中に。今のステージは黄色で大きく
			const int markCount = static_cast<int>(m_stageMarks.size());
			const int selected = m_cursor.GetSelectedStage();
			const float left = WINDOW_SHAPE.center.x - STAGE_MARK_SPACING * static_cast<float>(markCount - 1) * 0.5f;
			for (int i = 0; i < markCount; ++i)
			{
				const bool isCurrent = i == selected;
				const float scale = isCurrent ? STAGE_MARK_SIZE_CURRENT / STAGE_MARK_SIZE : 1.0f;
				const Vector4& color = isCurrent ? menu_color::Selected : STAGE_MARK_COLOR_OTHER;
				m_stageMarks[i]->Place(left + STAGE_MARK_SPACING * static_cast<float>(i), STAGE_MARK_Y, scale, color, 45.0f, group);
			}
		}


		void StageSelectMenu::PlaceDirectionIcons(const UIGroupTransform& group)
		{
			// ひし形の列の両わき（ステージの数で列の幅が変わるので、それに合わせる）
			const int markCount = static_cast<int>(m_stageMarks.size());
			const float marksHalfWidth = STAGE_MARK_SPACING * static_cast<float>(markCount - 1) * 0.5f;
			const float iconX = marksHalfWidth + DPAD_GAP + m_dpadLeft.width * 0.5f;
			m_dpadLeft.Place(WINDOW_SHAPE.center.x - iconX, STAGE_MARK_Y, m_leftPress.GetValue(), menu_color::White, 0.0f, group);
			m_dpadRight.Place(WINDOW_SHAPE.center.x + iconX, STAGE_MARK_Y, m_rightPress.GetValue(), menu_color::White, 0.0f, group);
		}
	}
}
