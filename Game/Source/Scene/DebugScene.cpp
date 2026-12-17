/**
 * @file DebugScene.cpp
 * @brief インゲーム（ステージを遊ぶシーン）
 */
#include "stdafx.h"
#include "DebugScene.h"

#include "imgui.h"
#include "ResultScene.h"
#include "Source/Actor/Character/CharacterStateMachine.h"
#include "Source/Actor/Character/CharacterStatus.h"
#include "Source/Camera/CameraStageBounds.h"
#include "Source/Core/Math/MathUtil.h"
#include "Source/Core/DebugUI.h"
#include "Source/Effect/EffectList.h"
#include "Source/PlayLog/PlayLog.h"
#include "Source/Replay/ReplaySystem.h"
#include "Source/Save/SaveData.h"
#include "Source/Scene/SceneManager.h"
#include "Source/Sound/SoundManager.h"
#include "Source/Stage/StageCatalog.h"
#include "Source/Stage/StageLoader.h"
#include "Source/Timer/TimerParameter.h"
#include "StageIntroScene.h"
#include <cmath>


namespace
{
	/** プレイヤーの開始位置（足元。JSON の "playerStart" を読むまでの仮の値） */
	const app::math::Vec2 PLAYER_START_POSITION = { 230.0f, 0.0f };
	/** これより下に落ちたら死亡（死亡判定の範囲 KillZone を置き忘れた穴でも、ここまで落ちたら死ぬ） */
	constexpr float KILL_Y = -1000.0f;
	/** 死んでからリスタートするまでの時間 */
	constexpr float RESTART_DELAY = 2.0f;

	/** 氷が溶けきったときに出す湯気の大きさ（Mist.efk の煙。大きさ 1 で幅 10 ほど） */
	constexpr float ICE_STEAM_PUFF_SCALE = 24.0f;

	/**
	 * 次のステージ・リザルトへ移るときのフェードの時間
	 * （丸く閉じるフェードで真っ暗になってから移るので、暗くなる間は真っ暗のまま。明るくなるのにこの時間をかける）
	 */
	constexpr float CLEAR_FADE_TIME = 0.5f;

	/** リプレイを始める・やめるときに、このステージを作り直すフェードの時間 */
	constexpr float REPLAY_FADE_TIME = 0.3f;

	/** マウスでプレイヤーをつかむとき、体の箱をどれだけ広げてつかめるようにするか */
	constexpr float PLAYER_PICK_MARGIN = 20.0f;
	/** プレイヤーをつかんでいる間、画面の端からこのピクセル以内にマウスがあると、カメラがその向きへ動く */
	constexpr float DRAG_EDGE_MARGIN = 120.0f;
	/** そのときのカメラの速さ（画面のいちばん端での速さ。端に近いほど速い） */
	constexpr float DRAG_EDGE_SPEED = 1500.0f;
}


namespace app
{
	DebugScene::DebugScene()
		: m_inputDevice(0)
		, m_frameInput()
		, m_playerStartPosition(PLAYER_START_POSITION)
		, m_respawnPosition(PLAYER_START_POSITION)
		, m_stageMessages()
		, m_respawnName()
		, m_stageBodies()
		, m_deadTimer(0.0f)
		, m_isCleared(false)
		, m_warpCount(0)
		, m_isDraggingPlayer(false)
		, m_dragGrabOffset()
		, m_dragCameraTarget()
		, m_timeUpTimer(0.0f)
		, m_isDeathLogged(false)
		, m_isCameraLocking(false)
	{}


	DebugScene::~DebugScene()
	{
		// リプレイ：記録していたら、ここまでの記録をファイルに書き出す（クリア・タイトルへ戻る・リプレイを見る・ゲームを終える）
		if (app::replay::ReplaySystem::IsCreated())
		{
			app::replay::ReplaySystem::Get().EndStage();
		}
	}


	bool DebugScene::Start()
	{
		// ステージ（今のステージの JSON を読む。どのファイルかは StageCatalog.h）
		m_stageEditor.SetStageInfo(&app::stage::GetCurrentStageInfo());
		LoadStage();
		// リプレイ：再生が予約されていれば再生、なければここから記録する
		app::replay::ReplaySystem::Get().BeginStage(app::stage::GetCurrentStageIndex(), app::stage::GetCurrentStageInfo().name);
		const bool isReplay = app::replay::ReplaySystem::Get().IsPlaying();
		// プレイログ：リプレイの再生中は記録しない（同じ死亡やクリアを二重に数えないように）
		app::playlog::PlayLog::Get().SetSuspended(isReplay);
		// プレイログ：ここからの記録はこのステージのもの
		app::playlog::PlayLog::Get().StartStage(app::stage::GetCurrentStageInfo().name);
		// 続きの記録：途中でやめても、このステージから続けられる（リプレイの再生中は変えない）
		if (!isReplay)
		{
			app::save::SaveProgress(app::stage::GetCurrentStageIndex());
		}

		// BGM
		SoundManager::Get().PlayBGM(enSoundKind_InGame);

		// 煙のエフェクトを読み込んでおく（EffectEmitter::Init より先に必要。番号とファイルは EffectList）
		app::effect::Load(app::effect::EffectID::Smoke);

		// 地形の描画（石積みの遺跡。Box.tkm + rock.DDS で、UV はワールド座標から作る：Assets/shader/stage.fx）
		app::stage::StageRenderer::Config rendererConfig;
		rendererConfig.modelPath = "Assets/modelData/Box.tkm";
		rendererConfig.upAxis = enModelUpAxisZ;
		rendererConfig.modelSize = Vector3(100.0f, 100.0f, 100.0f);
		rendererConfig.isPlane = false;
		rendererConfig.isPivotAtBottom = true;
		m_stageRenderer.Init(rendererConfig);
		// ステージの奥の背景（遺跡の回廊と松明。Assets/modelData/background/ と Assets/shader/background.fx）
		m_backgroundRenderer.Init();

		// 光（半透明。Assets/shader/lightBeam.fx）
		m_lightBeamRenderer.Init(app::render::LightBeamRenderer::Config());
		// 暗がり（半透明。Assets/shader/darkness.fx）
		m_darknessRenderer.Init(app::render::DarknessRenderer::Config());

		// ギミックの描画（Assets/modelData/gimmick/ の仮モデル）
		m_gimmickRenderer.Init(app::stage::GimmickRenderer::Config());
		// ギミックの印（電球マーク・歯車・レール。Assets/shader/gimmickMark.fx）
		m_gimmickMarkRenderer.Init();
		// 反射鏡の縁取り（鏡と同じモデルの裏側を1色で描く。Assets/shader/mirrorOutline.fx。調整値は MirrorOutlineParameter.h）
		m_mirrorOutlineRenderer.Init();
		// 壁画（奥に残った壁と操作の絵。Assets/shader/mural.fx・Assets/sprite/mural/）
		m_muralRenderer.Init();
		// ゴールの門（Assets/modelData/object/ の goal_～.tkm）と、クリアの演出（扉が開く → 丸く閉じるフェード）
		m_goalGateRenderer.Init();
		m_clearSequence.Init();
		m_irisWipe.Init();
		// ステージ開始の演出（小さい丸から開いていく。時間は StartParameter.h）
		m_startSequence.Init();
		// 色の光のギミック（色センサー・扉の色の印・色の付いた光源）
		m_colorLightRenderer.Init(app::stage::ColorLightRenderer::Config());
		// モデルで描くようになったので、デバッグ表示は当たり判定の枠とキャラクターだけにする（Display で切り替えられる）
		m_overlay.isFillBlocks = false;
		m_overlay.isDrawGimmicks = false;
		m_overlay.isDrawLight = false;

		// プレイヤー
		// パッドの入力は直接読ませず、毎フレーム写しを入れる m_frameInput を読ませる（リプレイで記録の入力に差し替えるため）
		m_player.SetInputDevice(&m_frameInput);
		m_player.SetCollisionWorld(&m_stage);
		m_player.SetPosition(m_playerStartPosition);

		// NewGO していないので、Start は自分で呼ぶ（モデルの読み込みとステートマシンの準備）
		m_player.Start();

		// エディタとデバッグ表示にキャラクターを登録
		m_stageEditor.AddCharacter("Player", &m_player);
		m_overlay.AddCharacter("Player", &m_player);

		// SE：今の状態を覚えておく（ここからの変化で鳴らす）
		m_sePlayer.Reset(m_stage, m_player);
		// エフェクト：SE と同じく、今の状態を覚えておく（ここからの変化で出す）
		m_effectPlayer.Reset(m_player);

		// カメラ（投影の設定。ズームなどの値は CameraParameter.h）
		m_gameCamera.Init(g_camera3D);
		// 特定の場面でだけ寄るカメラ（寄り方の値は EventCameraParameter.h）。今の状態を覚えておく（ここからの変化で寄る）
		m_eventCamera.Init();
		m_cameraEventDetector.Reset(m_stage);
		// ステージ開始の演出：寄ったカメラと小さい丸から始める
		BeginStartSequence();
		// 最初のフレームからプレイヤーを映す（原点からすべってこないように。寄った見え方ですぐ映す）
		UpdateCamera(0.0f, true);

		// 時間制限（制限時間は StageCatalog.h の表）と、その表示
		m_timerUI.Init();
		StartTimer();
		// リプレイ：最初のフレームで今の時間制限を必ず残し、そこからの変化を見る（手で変えたらリプレイに残す）
		m_timerStateAfterStep.reset();
		// リプレイの再生中に出す「● リプレイ中」
		m_replayIndicatorUI.Init();

		// 反射鏡のインタラクト表示（画像は Assets/sprite/prompt/）
		m_mirrorPromptUI.Init();

		// デバッグウィンドウ「Game (F2)」で調整する相手
		app::InGameEditTargets editTargets;
		editTargets.player = &m_player;
		editTargets.stage = &m_stage;
		editTargets.stageTimer = &m_stageTimer;
		editTargets.timerUI = &m_timerUI;
		editTargets.mirrorPromptUI = &m_mirrorPromptUI;
		editTargets.camera = &m_gameCamera;
		editTargets.eventCamera = &m_eventCamera;
		editTargets.sePlayer = &m_sePlayer;
		editTargets.effectPlayer = &m_effectPlayer;
		editTargets.overlay = &m_overlay;
		editTargets.darknessRenderer = &m_darknessRenderer;
		editTargets.stageRenderer = &m_stageRenderer;
		editTargets.backgroundRenderer = &m_backgroundRenderer;
		editTargets.gimmickRenderer = &m_gimmickRenderer;
		editTargets.gimmickMarkRenderer = &m_gimmickMarkRenderer;
		editTargets.mirrorOutlineRenderer = &m_mirrorOutlineRenderer;
		editTargets.muralRenderer = &m_muralRenderer;
		editTargets.clearSequence = &m_clearSequence;
		editTargets.startSequence = &m_startSequence;
		editTargets.goalGateRenderer = &m_goalGateRenderer;
		editTargets.irisWipe = &m_irisWipe;
		m_inGameEditor.Init(editTargets);

		return true;
	}


	void DebugScene::Update()
	{
		// デバッグ用の表示が OFF の間は、F1 / F2 / F3 / F5 も ImGui のウィンドウも使わない（見えないウィンドウを触らないように）
		const bool isDebugUI = app::debug::IsDebugUIVisible();
		if (isDebugUI)
		{
			UpdateHotkeys();
		}
		ApplyTuning();

		// ゲームを進める（記録中はいつも1回。リプレイの再生中は、早送りなら何回も・一時停止なら0回）
		// 記録中は今のフレームを記録してそのまま使い、再生中は記録したフレーム（入力と経過時間）を使う
		app::replay::ReplaySystem& replay = app::replay::ReplaySystem::Get();
		// リプレイの再生中は、マウスでプレイヤーを動かせない（記録とずれるため）
		const bool isPlayerDragEnabled = isDebugUI && !replay.IsPlaying();
		const int stepCount = replay.GetStepCount();
		float playedTime = 0.0f;
		for (int i = 0; i < stepCount; ++i)
		{
			const app::replay::ReplayFrame frame = replay.NextFrame(MakeLiveFrame());
			UpdateGameplay(frame, isPlayerDragEnabled);
			playedTime += frame.deltaTime;
		}

		// 見た目（ゲームを進めた時間だけ進める。一時停止中は止まったまま）
		UpdatePresentation(playedTime);
		// 「● リプレイ中」（一時停止中も点滅させるので、今のフレームの時間で進める）
		m_replayIndicatorUI.Update(replay.IsPlaying(), g_gameTime->GetFrameDeltaTime());

		if (isDebugUI)
		{
			DrawImGui();
		}
	}


	app::replay::ReplayFrame DebugScene::MakeLiveFrame() const
	{
		app::replay::ReplayFrame frame;
		frame.deltaTime = g_gameTime->GetFrameDeltaTime();
		frame.isTransitioning = SceneManager::GetInstance() != nullptr && SceneManager::GetInstance()->IsTransitioning();
		frame.input = app::input::InputSnapshot::Capture(m_inputDevice);
		// 記録を始めた最初のフレーム・前のフレームでゲームを進め終わったあとに時間制限が変わっていたら（デバッグの Stop Timer・+10s など）、今の状態を残す
		// 再生では、そのフレームの最初に同じ状態にするので、リプレイを始めたときの時間制限も記録したときと同じになる
		const app::timer::TimerManualState timerState = m_stageTimer.GetManualState();
		if (!m_timerStateAfterStep || timerState != *m_timerStateAfterStep)
		{
			frame.timerChange = timerState;
		}
		return frame;
	}


	void DebugScene::UpdateGameplay(const app::replay::ReplayFrame& frame, const bool isPlayerDragEnabled)
	{
		const float deltaTime = frame.deltaTime;
		// プレイヤーが読む入力（PlayerController はこれを読むだけなので、記録でも今の入力でも同じように動く）
		m_frameInput.SetSnapshot(frame.input);
		// 時間制限を手で変えていたら、同じように変える（記録中は今の状態のままなので何も変わらない）
		if (frame.timerChange)
		{
			m_stageTimer.ApplyManualState(*frame.timerChange);
		}

		// 順番が大事：ステージ（光・扉・氷・足場）→ プレイヤー → 反射鏡の操作
		// ギミック（暗がりの足場・動く足場・手前の壁）は、前のフレームのプレイヤーの位置を見る
		m_stageBodies.clear();
		m_stageBodies.push_back(m_player.GetController().GetBounds());
		// カメラがギミックに寄っている間は、寄っているギミックだけ動かし、ほかのギミックとプレイヤーは止める（引き始めたら全部動く）
		// デバッグでプレイヤーをつかんでいる間は止めない（つかんでいる間はイベントカメラの時間も止まるので、止めると寄ったままになる）
		const bool isFocusingGimmick = m_eventCamera.IsLockingPlayer() && !m_isDraggingPlayer;
		if (isFocusingGimmick)
		{
			m_stage.UpdateOnly(deltaTime, m_stageBodies, m_cameraEventDetector.GetFocusedGimmick());
			// 鏡の操作は止めるが、止まる前のフレームに「回した」印は消す（残ると回す音が鳴り続ける）
			m_mirrorInteractor.ClearFrameEvents();
		}
		else
		{
			m_stage.Update(deltaTime, m_stageBodies);
			UpdatePlayerActions(deltaTime, isPlayerDragEnabled);
		}

		// つかんで動かしている間は、ワープ・ゴール・チェックポイントに触れても反応しない（離したあとで反応する）
		if (!m_isDraggingPlayer)
		{
			UpdateWarpAndGoal();
			UpdateCheckpoint();
		}
		UpdateStageEvents();
		// SE：ステージ・プレイヤー・鏡の操作が全部終わってから、変化を見て鳴らす
		m_sePlayer.Update(deltaTime, m_stage, m_player, m_mirrorInteractor);
		// エフェクト：SE と同じく、プレイヤーの変化を見て出す
		m_effectPlayer.Update(deltaTime, m_player);
		// カメラの演出：ギミックを解いた場面を見つけたら寄る（SE と同じく、全部の更新が終わってから変化を見る）
		// 寄るのはステージエディタで「Camera Focus」にしたギミックだけ
		m_cameraEventDetector.Update(m_stage, m_eventCamera);
		// 寄っている間はプレイヤーを動けなくする（引き始めたら動ける）
		UpdateCameraLock();
		// クリアの演出（扉が開く → 丸く閉じる）の時間を進める
		m_clearSequence.Update(deltaTime);
		// ステージ開始の演出（小さい丸 → 丸が開く）の時間を進める
		UpdateStartSequence(deltaTime, frame.isTransitioning);
		UpdateTimer(deltaTime, frame.isTransitioning);
		UpdateRestart(deltaTime);

		// カメラ（イベントカメラが「寄っている間は動けない」を決めるので、ゲームを進めるほうで更新する）
		// つかんで動かしている間は、プレイヤーを追いかけない（追いかけると、マウスの下のステージの位置がずれ続けてしまうため）
		// 代わりに、マウスを画面の端に近づけたときだけカメラを動かす
		if (m_isDraggingPlayer)
		{
			UpdateDragCamera(deltaTime);
		}
		else
		{
			UpdateCamera(deltaTime, false);
		}

		// リプレイ：ゲームを進め終わったときの時間制限を覚えておく（次のフレームまでに変わったら、手で変えたということ）
		m_timerStateAfterStep = m_stageTimer.GetManualState();
	}


	void DebugScene::UpdatePresentation(const float deltaTime)
	{
		m_stageRenderer.Update(m_stage);
		m_gimmickRenderer.Update(m_stage);
		m_goalGateRenderer.Update(m_stage, m_clearSequence, deltaTime);
		m_gimmickMarkRenderer.Update(m_stage, deltaTime);
		m_muralRenderer.Update(m_stage);
		m_lightBeamRenderer.Update(m_stage);
		m_colorLightRenderer.Update(m_stage, deltaTime);
		// 背景も見えている所だけ置くので、カメラを動かしたあとに更新する
		m_backgroundRenderer.Update(m_stage, *g_camera3D, m_gameCamera.GetParameter().isOrtho, deltaTime);
		// 反射鏡の縁取り（線の太さを画面のピクセルで決めるので、カメラを動かしたあとに更新する。鏡と同じ形・傾きで置く）
		m_mirrorOutlineRenderer.Update(m_stage, m_gimmickRenderer.GetMirrorShape(), *g_camera3D, m_gameCamera.GetParameter().isOrtho);
		{
			// 暗がりもカメラの向きを使うので、カメラを動かしたあとに更新する（プレイヤーのまわりは少し明るくする）
			const app::math::Rect body = m_player.GetController().GetBounds();
			m_darknessRenderer.Update(m_stage, (body.min + body.max) * 0.5f, m_gameCamera.GetParameter().isOrtho);
		}
		// 反射鏡のインタラクト表示（鏡の位置を画面の位置に変えるので、鏡の操作とカメラを動かしたあとに更新する）
		// ・ゴールしたあと・時間切れの間・デバッグでプレイヤーをつかんでいる間は出さない
		// ・B で鏡をつかむのを止める物（日よけ板）は使っていないので、いつもつかめる（canGrab = true）
		m_mirrorPromptUI.Update(m_stage, m_mirrorInteractor, m_player,
			true,
			!m_isCleared && !m_stageTimer.IsTimeUp() && !m_isDraggingPlayer,
			deltaTime);
		{
			// 丸く閉じるフェード（プレイヤーの体の真ん中を中心にする。カメラを動かしたあとに更新する）
			// ステージ開始（丸が開いていく）とクリア（丸が閉じていく）の、閉じているほうを使う
			const app::math::Rect body = m_player.GetController().GetBounds();
			const app::math::Vec2 center = (body.min + body.max) * 0.5f;
			const float closeRate = app::math::Max(m_clearSequence.GetIrisCloseRate(), m_startSequence.GetIrisCloseRate());
			m_irisWipe.Update(closeRate, Vector3(center.x, center.y, 0.0f));
		}
		SceneLight::GetInstance()->Update();
	}


	void DebugScene::Render(RenderContext& rc)
	{
		m_backgroundRenderer.Draw(rc);
		m_muralRenderer.Draw(rc);
		m_stageRenderer.Draw(rc);
		m_gimmickRenderer.Draw(rc);
		m_goalGateRenderer.Draw(rc);
		m_gimmickMarkRenderer.Draw(rc);
		m_colorLightRenderer.DrawOpaque(rc);
		m_player.Render(rc);
		// 半透明の物は、ほかのモデルを全部登録したあとに登録する（エンジンは登録した順に描く）
		// 色センサーの窓・扉の色の印（半透明）
		m_colorLightRenderer.DrawTranslucent(rc);
		// 反射鏡の縁取り（半透明。暗がりより先に登録して、暗がりの中では一緒に暗くなるようにする）
		m_mirrorOutlineRenderer.Draw(rc);
		// 暗がり（半透明。光より先に登録して、暗がりの中でも光の筋が見えるようにする）
		m_darknessRenderer.Draw(rc);
		// 光（半透明。最後に登録する）
		m_lightBeamRenderer.Draw(rc);
		// 暗い部屋の手前の壁（半透明。中の光や炎も隠したいので、3D の一番最後に登録する）
		m_darknessRenderer.DrawFrontWalls(rc);
		// 反射鏡のインタラクト表示（2D の画像は 3D のあとに描かれる。時間制限の表示より下に出す）
		m_mirrorPromptUI.Render(rc);
		// 時間制限の表示（2D の画像は 3D のあとに描かれる。ポーズ画面はこの上に出る）
		m_timerUI.Render(rc);
		// 丸く閉じるフェード（全部の画像より手前に出す。SceneManager のフェードはさらにこの上）
		m_irisWipe.Draw(rc);
		// 「● リプレイ中」（丸く閉じても見えるように、フェードより手前に出す）
		m_replayIndicatorUI.Render(rc);
	}


	bool DebugScene::RequestScene(uint32_t& id, float& fadeTime)
	{
		// リプレイを始める・やめる・前に戻るときは、このステージを作り直す（次の Start で再生か記録が始まる）
		if (app::replay::ReplaySystem::Get().IsRestartRequested())
		{
			id = DebugScene::ID();
			fadeTime = REPLAY_FADE_TIME;
			return true;
		}
		// リプレイの再生中は、ゴールしても次のステージへ進まない（最後まで再生したら止まる）
		if (app::replay::ReplaySystem::Get().IsPlaying())
		{
			return false;
		}
		// クリアの演出（扉が開く → 丸く閉じる → 真っ暗で少し待つ）が終わったら移る
		if (m_isCleared && m_clearSequence.IsFinished())
		{
			fadeTime = CLEAR_FADE_TIME;
			// BGM は次のシーンで鳴らし直す（ステージの番号を出している間は鳴らさない）
			SoundManager::Get().FadeOutBGM(CLEAR_FADE_TIME);
			const int nextStage = app::stage::GetCurrentStageIndex() + 1;
			if (nextStage < app::stage::STAGE_COUNT)
			{
				// 次のステージがある：「STAGE 〇」を出してから、インゲームを作り直す
				// （新しい DebugScene の Start が次のステージの JSON を読む）
				app::stage::SetCurrentStageIndex(nextStage);
				// 続きの記録：「STAGE 〇」の間にやめても、次のステージから続けられる
				app::save::SaveProgress(nextStage);
				id = StageIntroScene::ID();
			}
			else
			{
				// 最後のステージ：ゲームクリア（リザルトへ）
				id = ResultScene::ID();
				app::playlog::PlayLog::Get().RecordGameClear();
				// 最後までクリアしたので、続きはない（タイトルの CONTINUE は押せなくなる）
				app::save::EraseProgress();
			}
			return true;
		}
		return false;
	}


	bool DebugScene::LoadStage()
	{
		m_stageMessages.clear();
		const bool isLoaded = app::stage::LoadStageFromJson(m_stage, app::stage::GetCurrentStageInfo(), m_stageMessages);
		// 読めなかった理由や、飛ばしたギミックを出力ウィンドウにも出す
		for (const std::string& message : m_stageMessages)
		{
			OutputDebugStringA(("[Stage] " + message + "\n").c_str());
		}
		if (isLoaded)
		{
			m_playerStartPosition = m_stage.GetPlayerStart();
			m_respawnPosition = m_playerStartPosition;
		}
		return isLoaded;
	}


	void DebugScene::ReloadStage()
	{
		// 読めなかったら（文法の間違いなど）今のステージのまま
		if (!LoadStage())
		{
			return;
		}
		// 作り直したらチェックポイントも最初から
		m_respawnPosition = m_playerStartPosition;
		m_respawnName.clear();
		RestartPlayers();
		// 時間制限も最初から（ステージを切り替えたときは、そのステージの制限時間になる）
		StartTimer();
	}


	void DebugScene::ChangeStage(const int index)
	{
		app::stage::SetCurrentStageIndex(index);
		// エディタの保存先も切り替える
		m_stageEditor.SetStageInfo(&app::stage::GetCurrentStageInfo());
		// プレイログ：ここからの記録は切り替えたステージのもの
		app::playlog::PlayLog::Get().StartStage(app::stage::GetCurrentStageInfo().name);
		// リプレイ：前のステージの記録を終えて、切り替えたステージの記録を始める
		// （シーンを作り直していないので、最初からの再生とはずれるかもしれない印を付ける）
		app::replay::ReplaySystem::Get().EndStage();
		app::replay::ReplaySystem::Get().BeginStage(index, app::stage::GetCurrentStageInfo().name);
		app::replay::ReplaySystem::Get().MarkDebugEdited();
		// 切り替えた所から記録が始まるので、次のフレームで今の時間制限を必ず残す
		m_timerStateAfterStep.reset();
		// 続きの記録も切り替えたステージにする
		app::save::SaveProgress(index);
		ReloadStage();
	}


	void DebugScene::RestartPlayers(const bool isResetGimmicks)
	{
		// 死んだときは仕掛けを戻さない（攻略の途中の状態のまま、チェックポイントから再開）
		if (isResetGimmicks)
		{
			m_stage.ResetRuntimeState();
		}
		// 鏡をつかんでいたら離す（鏡の向きはそのまま）
		m_mirrorInteractor.Reset();

		m_player.SetPosition(m_respawnPosition);
		m_player.SetFacing(1);

		// コントローラー・ステータス・ステートマシンを作り直す（モデルはそのまま）
		m_player.SetupCharacter();
		// 死亡ステートで止めた入力を戻す
		m_player.GetPlayerController().SetEnabled(true);

		m_deadTimer = 0.0f;
		m_isCleared = false;
		// クリアの演出をやめる（扉を閉じ、丸く閉じるフェードも消す）
		m_clearSequence.Reset();
		// ステージ開始の演出もやめる（丸を消す。操作は上で戻している）
		m_startSequence.Reset();
		// カメラの演出もやめて、今の仕掛けの状態を覚え直す（開いたままの扉で寄らないように）
		m_eventCamera.Reset();
		m_cameraEventDetector.Reset(m_stage);
		// 演出をやめたので、動けなくしていた印も消す（操作は上で戻している）
		m_isCameraLocking = false;
		UpdateCamera(0.0f, true);

		// SE：仕掛けを戻したぶんの音（扉が閉じた・受光器が消えた）は鳴らさずに覚え直して、再開の音だけ鳴らす
		m_sePlayer.Reset(m_stage, m_player);
		m_sePlayer.Play(enSoundKind_PlayerRespawn);
		// エフェクト：今の状態を覚え直す（リスタートでステートが変わっても出さない）
		m_effectPlayer.Reset(m_player);
	}


	void DebugScene::UpdateWarpAndGoal()
	{
		if (m_player.GetStatus()->IsDead() || m_isCleared)
		{
			return;
		}
		const app::math::Rect body = m_player.GetController().GetBounds();

		// ワープ：体の中心が入ったら飛ばす（はずれの通路は入口へ、正解の通路はゴールの部屋へ）
		if (const app::stage::WarpZone* warp = m_stage.FindWarpZone(body))
		{
			TeleportPlayer(warp->destination);
			++m_warpCount;
			m_sePlayer.Play(enSoundKind_Warp);
			return;
		}

		// ゴール：触れたらクリア（操作を止めて、扉を開く → 丸く閉じるフェード → 次のステージへ）
		if (const app::stage::Goal* goal = m_stage.FindGoal(body))
		{
			m_isCleared = true;
			m_clearSequence.Start(*goal);
			// カメラの演出：プレイヤーとゴールの扉に寄る
			m_eventCamera.Play(app::camera::CameraEvent::Goal(goal->rect));
			m_player.GetPlayerController().SetEnabled(false);
			// 時間を止める（残り時間はそのまま表示しておく）
			m_stageTimer.SetRunning(false);
			// プレイログ：クリアタイム（今の挑戦で経った時間）
			app::playlog::PlayLog::Get().RecordClear(app::playlog::PlayTime(m_stageTimer.GetElapsed()));
			app::replay::ReplaySystem::Get().RecordEvent(app::replay::ReplayEventType::Clear);
			// 鏡を引きずっていたら音を止めて、ゴールの音を鳴らす
			m_sePlayer.StopLoops();
			m_sePlayer.Play(enSoundKind_Goal);
		}
	}


	void DebugScene::TeleportPlayer(const app::math::Vec2& destination)
	{
		// 体の位置（コントローラー）と見た目の位置の両方を動かす。速度はそのままなので走り続ける
		m_player.GetController().SetPosition(destination);
		m_player.SetPosition(destination);
		// 鏡を引きずっていたら離す
		m_mirrorInteractor.Reset();
		UpdateCamera(0.0f, true);
	}


	void DebugScene::UpdatePlayerDrag()
	{
		const ImGuiIO& io = ImGui::GetIO();
		// 死んでいる・ゴールした・時間切れの間は動かさない
		const bool canDrag = !m_player.GetStatus()->IsDead() && !m_isCleared && !m_stageTimer.IsTimeUp();
		app::math::Vec2 mouseWorld;
		const bool hasMouse = ScreenToStage(io.MousePos.x, io.MousePos.y, mouseWorld);

		if (!m_isDraggingPlayer)
		{
			// ImGui のウィンドウの上でのクリックは、ウィンドウの操作なので使わない
			if (!canDrag || !hasMouse || io.WantCaptureMouse)
			{
				return;
			}
			app::math::Rect body = m_player.GetController().GetBounds();
			body.min -= app::math::Vec2(PLAYER_PICK_MARGIN, PLAYER_PICK_MARGIN);
			body.max += app::math::Vec2(PLAYER_PICK_MARGIN, PLAYER_PICK_MARGIN);
			const bool isOverPlayer = mouseWorld.x >= body.min.x && mouseWorld.x <= body.max.x
				&& mouseWorld.y >= body.min.y && mouseWorld.y <= body.max.y;
			if (isOverPlayer && !io.KeyCtrl)
			{
				// つかめることがわかるように、手の形のカーソルにする
				ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
			}
			if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))
			{
				return;
			}
			if (io.KeyCtrl)
			{
				// Ctrl + クリック：クリックした所へワープ（足元をクリックした点にする）
				DropPlayerAt(mouseWorld);
				return;
			}
			if (!isOverPlayer)
			{
				return;
			}
			// つかむ（鏡を引きずっていたら離す）
			m_isDraggingPlayer = true;
			// リプレイ：つかんで動かした動きは入力ではないので、記録とずれるかもしれない印を付ける
			app::replay::ReplaySystem::Get().MarkDebugEdited();
			m_dragGrabOffset = m_player.GetPosition() - mouseWorld;
			// カメラは今プレイヤーを見ているので、そこから動かし始める
			m_dragCameraTarget = m_player.GetPosition();
			m_mirrorInteractor.Reset();
		}

		if (!canDrag)
		{
			m_isDraggingPlayer = false;
			return;
		}
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		// つかんでいる間：マウスに合わせて動かし、落ちないように速さを 0 にしておく（壁や床の中にも置ける）
		if (hasMouse)
		{
			const app::math::Vec2 foot = mouseWorld + m_dragGrabOffset;
			m_player.GetController().SetPosition(foot);
			m_player.GetController().SetVelocity(app::math::Vec2(0.0f, 0.0f));
			m_player.SetPosition(foot);
		}
		// 離した：その場所に止まった状態で置き直す
		if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
		{
			m_isDraggingPlayer = false;
			DropPlayerAt(m_player.GetPosition());
		}
	}


	bool DebugScene::ScreenToStage(const float screenX, const float screenY, app::math::Vec2& outWorld) const
	{
		const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
		if (displaySize.x <= 0.0f || displaySize.y <= 0.0f)
		{
			return false;
		}
		// 画面のピクセル → -1〜1 の座標（DrawImGui の projector の逆）
		const float ndcX = screenX / displaySize.x * 2.0f - 1.0f;
		const float ndcY = 1.0f - screenY / displaySize.y * 2.0f;
		// 画面の一番手前（0）と一番奥（1）の2点をワールドに戻し、その2点を結ぶ線が z = 0 の面と交わる所を求める
		// （透視投影でも平行投影でも同じ計算でよい）
		const Matrix& inverse = g_camera3D->GetViewProjectionMatrixInv();
		Vector4 nearPoint(ndcX, ndcY, 0.0f, 1.0f);
		Vector4 farPoint(ndcX, ndcY, 1.0f, 1.0f);
		inverse.Apply(nearPoint);
		inverse.Apply(farPoint);
		if (std::abs(nearPoint.w) < 0.0001f || std::abs(farPoint.w) < 0.0001f)
		{
			return false;
		}
		const Vector3 a(nearPoint.x / nearPoint.w, nearPoint.y / nearPoint.w, nearPoint.z / nearPoint.w);
		const Vector3 b(farPoint.x / farPoint.w, farPoint.y / farPoint.w, farPoint.z / farPoint.w);
		const float dz = b.z - a.z;
		if (std::abs(dz) < 0.0001f)
		{
			// 線が z = 0 の面と平行（ふつうは起きない）
			return false;
		}
		const float t = -a.z / dz;
		outWorld = app::math::Vec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t);
		return true;
	}


	void DebugScene::DropPlayerAt(const app::math::Vec2& foot)
	{
		// リプレイ：入力ではない動きなので、記録とずれるかもしれない印を付ける（Ctrl + クリックのワープ・離したとき）
		app::replay::ReplaySystem::Get().MarkDebugEdited();
		// RestartPlayers と同じように、コントローラー・ステータス・ステートマシンを作り直す
		// （速さ・落ちた高さ・崖つかまりなどが残っていると、置いた直後に落下ダメージを受けることがあるため）
		// ステージの仕掛けは戻さない
		const int facing = m_player.GetFacing();
		m_player.SetPosition(foot);
		m_player.SetFacing(facing);
		m_player.SetupCharacter();
		m_player.GetPlayerController().SetEnabled(true);
		m_mirrorInteractor.Reset();
		m_deadTimer = 0.0f;
		UpdateCamera(0.0f, true);
	}


	void DebugScene::UpdateDragCamera(const float deltaTime)
	{
		const ImGuiIO& io = ImGui::GetIO();
		app::math::Vec2 scroll(0.0f, 0.0f);
		// マウスがウィンドウの外（位置がない）なら動かさない
		if (ImGui::IsMousePosValid() && DRAG_EDGE_MARGIN > 0.0f)
		{
			// 端からの近さ（0 = 端から DRAG_EDGE_MARGIN 以上離れている 〜 1 = いちばん端・端の外）
			const auto edge = [](const float distance)
				{
					return app::math::Clamp01(1.0f - distance / DRAG_EDGE_MARGIN);
				};
			const ImVec2 mouse = io.MousePos;
			const ImVec2 size = io.DisplaySize;
			scroll.x = edge(size.x - mouse.x) - edge(mouse.x);
			// 画面は下向きが +、ステージは上向きが + なので逆にする
			scroll.y = edge(mouse.y) - edge(size.y - mouse.y);
		}
		m_dragCameraTarget += scroll * (DRAG_EDGE_SPEED * deltaTime);
		m_gameCamera.Update(deltaTime, Vector3(m_dragCameraTarget.x, m_dragCameraTarget.y, 0.0f));
	}


	void DebugScene::UpdateCheckpoint()
	{
		// 死んでいる間は更新しない（落ちていく途中でチェックポイントを通っても再開位置にしない）
		if (m_player.GetStatus()->IsDead())
		{
			return;
		}
		// 触れたチェックポイントは「通った」ことになり、旗が赤くなる
		if (const app::stage::Checkpoint* checkpoint = m_stage.ReachCheckpoint(m_player.GetController().GetBounds()))
		{
			// 新しいチェックポイントに触れたときだけ鳴らす（同じところに立っている間は鳴らさない）
			if (checkpoint->name != m_respawnName)
			{
				m_sePlayer.Play(enSoundKind_Checkpoint);
			}
			m_respawnPosition = checkpoint->GetSpawnPosition();
			m_respawnName = checkpoint->name;
		}
	}


	void DebugScene::UpdateStageEvents()
	{
		// ---- 氷が溶けきった瞬間：湯気（煙を小さくした物）を出す ----
		for (const app::stage::IceBlock& ice : m_stage.GetGimmicks().View<app::stage::IceBlock>())
		{
			if (ice.isMeltedThisFrame)
			{
				const app::math::Vec2 bottom((ice.rect.min.x + ice.rect.max.x) * 0.5f, ice.rect.min.y);
				PlaySmokePuff(Vector3(bottom.x, bottom.y + 20.0f, 0.0f), ICE_STEAM_PUFF_SCALE);
			}
		}
	}


	void DebugScene::PlaySmokePuff(const Vector3& position, const float scale)
	{
		// EffectEmitter は再生が終わると自分で DeleteGO される
		EffectEmitter* effect = NewGO<EffectEmitter>(0);
		effect->Init(app::effect::ToNumber(app::effect::EffectID::Smoke));
		effect->SetPosition(position);
		effect->SetScale(Vector3(scale, scale, scale));
		effect->Play();
		// 再生した瞬間に位置と大きさを反映する（しないと最初の1フレームだけ原点に出る）
		effect->Update();
	}


	void DebugScene::UpdateRestart(const float deltaTime)
	{
		// 奈落に落ちたら死亡
		const bool isInPit = IsInPit();
		if (isInPit)
		{
			m_player.GetStatus()->Kill();
		}

		// 時間切れのやり直しは UpdateTimer がする（ここで先にリスタートすると TIME UP の途中で動けてしまう）
		if (!m_player.GetStatus()->IsDead() || m_stageTimer.IsTimeUp())
		{
			m_deadTimer = 0.0f;
			m_isDeathLogged = false;
			return;
		}

		// プレイログ：死んだ最初のフレームで1回だけ記録する（奈落に落ちていれば奈落、それ以外は落下ダメージ）
		if (!m_isDeathLogged)
		{
			const app::math::Vec2 position = m_player.GetPosition();
			const app::playlog::DeathCause cause = isInPit
				? app::playlog::DeathCause::Pit
				: app::playlog::DeathCause::Damage;
			app::playlog::PlayLog::Get().RecordDeath(cause, position);
			app::replay::ReplaySystem::Get().RecordEvent(app::replay::ReplayEventType::Death);
			m_isDeathLogged = true;
			// カメラの演出：死んだプレイヤーに寄る（リスタートの Reset でふだんの見え方に戻る）
			m_eventCamera.Play(app::camera::CameraEvent::Death());
		}

		m_deadTimer += deltaTime;
		if (m_inGameEditor.IsAutoRestart() && m_deadTimer >= RESTART_DELAY)
		{
			// 仕掛けは今の状態のまま（溶かした氷・回した鏡・開いた扉などは戻さない）
			RestartPlayers(false);
		}
	}


	bool DebugScene::IsInPit() const
	{
		// 死亡判定の範囲を置き忘れた穴でも、ずっと下まで落ちたら死ぬ
		if (m_player.GetPosition().y < KILL_Y)
		{
			return true;
		}
		// デバッグでつかんで動かしている間は、死亡判定の範囲に触れても死なない（離したあとで反応する）
		if (m_isDraggingPlayer)
		{
			return false;
		}
		return m_stage.IsTouchingKillZone(m_player.GetController().GetBounds());
	}


	void DebugScene::UpdateTimer(const float deltaTime, const bool isTransitioning)
	{
		// フェードで画面が切り替わっている間（ステージに入った直後など）は数えない
		// ゴールしたあとは止めたまま（RestartPlayers で m_isCleared が戻ったら、また数える）
		// 切り替わり中かは ReplayFrame からもらう（リプレイでは、記録したときに切り替わり中だったかを使うため）
		// ステージ開始の演出で、丸が開き始める前（操作できない間）も数えない
		// カメラの演出で寄っていて動けない間も数えない
		m_stageTimer.SetRunning(!m_isCleared && !isTransitioning && !m_startSequence.IsHolding() && !m_eventCamera.IsLockingPlayer());
		// デバッグの Stop Timer で止めたら、デバッグ表示を OFF にしても止めたままにする（動かすときは Resume Timer を押す）
		m_stageTimer.Update(deltaTime);

		// 残りわずか（危険）の間は、表示の秒数が変わるたびに「ピッ」
		if (m_stageTimer.GetLevel() == app::timer::TimeLevel::Danger && m_stageTimer.IsSecondChangedThisFrame())
		{
			m_sePlayer.Play(enSoundKind_TimerTick);
		}

		// 時間切れになった瞬間：操作を止めて、鳴り続けている音を止めて、時間切れの音
		if (m_stageTimer.IsTimeUpThisFrame())
		{
			m_timeUpTimer = 0.0f;
			m_player.GetPlayerController().SetEnabled(false);
			m_mirrorInteractor.Reset();
			m_sePlayer.StopLoops();
			m_sePlayer.Play(enSoundKind_TimeUp);
			// プレイログ：時間切れまでに遊んだ時間（＝制限時間）
			app::playlog::PlayLog::Get().RecordTimeUp(app::playlog::PlayTime(m_stageTimer.GetElapsed()));
			app::replay::ReplaySystem::Get().RecordEvent(app::replay::ReplayEventType::TimeUp);
		}

		// TIME UP を少し見せてから、ステージを最初からやり直す（チェックポイントも消す）
		if (m_stageTimer.IsTimeUp())
		{
			m_timeUpTimer += deltaTime;
			if (m_timeUpTimer >= app::timer::TIME_UP_WAIT)
			{
				// ステージを JSON から読み直して、攻略前の状態に戻す
				// （ResetRuntimeState だけでは、プレイヤーが回した・動かした鏡が戻らないため）
				// 読めなかったとき（JSON の書き間違いなど）は今のステージのままで、下の RestartPlayers が仕掛けだけ戻す
				LoadStage();
				m_respawnPosition = m_playerStartPosition;
				m_respawnName.clear();
				RestartPlayers();
				m_stageTimer.Restart();
				m_timeUpTimer = 0.0f;
			}
		}

		// 表示（タイマーを進めたあとに更新する）
		m_timerUI.Update(m_stageTimer, deltaTime);
	}


	void DebugScene::StartTimer()
	{
		m_stageTimer.Start(app::stage::GetCurrentStageTimeLimit());
		m_timeUpTimer = 0.0f;
	}


	void DebugScene::BeginStartSequence()
	{
		// 小さい丸から始める（丸の閉じ具合は StartSequence、寄り方は EventCamera が決める）
		m_startSequence.Start();
		// 丸が開き始めるまで寄ったまま（Release で引き始める）
		m_eventCamera.Play(app::camera::CameraEvent::StageStart());
		// 丸が開き始めるまで操作できない
		m_player.GetPlayerController().SetEnabled(false);
	}


	void DebugScene::UpdateStartSequence(const float deltaTime, const bool isTransitioning)
	{
		// 画面の切り替え（SceneManager のフェード）の間は進めない（真っ暗な間に丸が開いてしまわないように）
		// 切り替わり中かは ReplayFrame からもらう（リプレイでは、記録したときに切り替わり中だったかを使うため）
		m_startSequence.Update(isTransitioning ? 0.0f : deltaTime);

		// 丸が開き始めた：カメラも引き始めて、操作できるようにする
		if (m_startSequence.IsOpenStartedThisFrame())
		{
			m_eventCamera.Release();
			// デバッグで先にクリアした・時間切れになった・カメラの演出で止めているときは、操作を戻さない
			if (!m_isCleared && !m_stageTimer.IsTimeUp() && !m_eventCamera.IsLockingPlayer())
			{
				m_player.GetPlayerController().SetEnabled(true);
			}
		}
	}


	void DebugScene::UpdatePlayerActions(const float deltaTime, const bool isPlayerDragEnabled)
	{
		// 経過時間を渡して動かす（リプレイでは記録した経過時間で動かすため）
		m_player.UpdateFrame(deltaTime);
		// デバッグ用：マウスでプレイヤーを動かす（プレイヤーの更新のあとに位置を上書きする）
		if (isPlayerDragEnabled)
		{
			UpdatePlayerDrag();
		}
		else
		{
			m_isDraggingPlayer = false;
		}
		// 反射鏡の操作（回す・引きずる）
		m_mirrorInteractor.Update(m_stage, m_player);
		// プレイヤーのアニメーション用：鏡をつかんでいるか・鏡を回したか（次のフレームのステートで使う）
		if (m_mirrorInteractor.IsDragging())
		{
			m_player.SetGrabbing(true, m_mirrorInteractor.GetDragOffsetX());
		}
		else
		{
			m_player.SetGrabbing(false, 0.0f);
		}
		if (m_mirrorInteractor.IsRotatedThisFrame())
		{
			m_player.NotifyObjectRotated();
		}
	}


	void DebugScene::UpdateCameraLock()
	{
		// 変わったときだけ切り替える（ほかの所で操作を止めた・戻したのを、毎フレーム上書きしないように）
		const bool isLocking = m_eventCamera.IsLockingPlayer();
		if (isLocking == m_isCameraLocking)
		{
			return;
		}
		m_isCameraLocking = isLocking;

		// 寄り始めた：動けなくする（コントローラーを止めると、鏡もつかめなくなる）
		if (isLocking)
		{
			m_player.GetPlayerController().SetEnabled(false);
			return;
		}
		// 引き始めた：ほかの理由で止めている間（ゴール・死亡・時間切れ・ステージ開始の演出）でなければ、動けるように戻す
		const bool isStoppedByOther = m_isCleared || m_player.GetStatus()->IsDead() || m_stageTimer.IsTimeUp() || m_startSequence.IsHolding();
		if (!isStoppedByOther)
		{
			m_player.GetPlayerController().SetEnabled(true);
		}
	}


	void DebugScene::UpdateCamera(const float deltaTime, const bool isImmediate)
	{
		// 全体表示で映すステージの範囲（エディタで地形を動かしても合うように、毎フレーム求め直す）
		app::math::Rect stageBounds;
		if (app::camera::CalcStageBounds(m_stage, stageBounds))
		{
			m_gameCamera.SetStageBounds(stageBounds);
		}
		else
		{
			m_gameCamera.ClearStageBounds();
		}

		// 演出で寄る見え方（演出していないときは効き具合 0 なので、ふだんの見え方のまま）
		m_eventCamera.Update(deltaTime, m_player.GetController().GetBounds());
		m_eventCamera.ApplyTo(m_gameCamera);

		// プレイヤーの足元を「見たい位置」として渡す（注視点の高さ・なめらかさ・投影は GameCamera が決める）
		const app::math::Vec2& playerPos = m_player.GetPosition();
		const Vector3 followPosition(playerPos.x, playerPos.y, 0.0f);
		if (isImmediate)
		{
			// リスタート・ワープの直後はすぐ追いつく
			m_gameCamera.SnapTo(followPosition);
		}
		else
		{
			m_gameCamera.Update(deltaTime, followPosition);
		}
	}


	void DebugScene::ApplyTuning()
	{
		// 重力などコントローラーに渡してある値は毎フレーム反映し直す（体の大きさはリスタートで反映）
		const app::actor::PlayerParameter& param = m_player.GetPlayerParameter();
		m_player.GetController().SetGravity(param.gravity);
		m_player.GetController().SetMaxFallSpeed(param.maxFallSpeed);
	}


	void DebugScene::UpdateHotkeys()
	{
		// 文字入力中はキー操作を無視する
		if (ImGui::GetIO().WantTextInput)
		{
			return;
		}
		if (ImGui::IsKeyPressed(ImGuiKey_F1, false))
		{
			m_stageEditor.isOpen = !m_stageEditor.isOpen;
		}
		if (ImGui::IsKeyPressed(ImGuiKey_F2, false))
		{
			m_inGameEditor.ToggleWindow();
		}
		if (ImGui::IsKeyPressed(ImGuiKey_F3, false))
		{
			// カメラ：ふだん（プレイヤーを追う）⇔ ステージ全体
			m_gameCamera.ToggleOverview();
		}
		// F5：リスタート（リプレイの再生中は使わない。記録とずれるため）
		if (ImGui::IsKeyPressed(ImGuiKey_F5, false) && !app::replay::ReplaySystem::Get().IsPlaying())
		{
			// リプレイ：入力ではない操作なので、記録とずれるかもしれない印を付ける
			app::replay::ReplaySystem::Get().MarkDebugEdited();
			RestartPlayers();
		}
	}


	void DebugScene::DrawImGui()
	{
		// ステージを3D画面に重ねて描く（ワールド座標 → 画面のピクセル座標）
		const auto projector = [](const app::math::Vec2& world, const float z, ImVec2& outScreen)
			{
				Vector4 clip(world.x, world.y, z, 1.0f);
				g_camera3D->GetViewProjectionMatrix().Apply(clip);
				if (clip.w <= 0.0001f)
				{
					// カメラの後ろ
					return false;
				}
				const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
				outScreen.x = (clip.x / clip.w * 0.5f + 0.5f) * displaySize.x;
				outScreen.y = (0.5f - clip.y / clip.w * 0.5f) * displaySize.y;
				return true;
			};
		m_overlay.Draw(ImGui::GetBackgroundDrawList(), m_stage, &m_mirrorInteractor, projector);

		m_stageEditor.Draw(m_stage);
		// デバッグウィンドウ「Game (F2)」。押されたボタンの処理は、ウィンドウを描き終わってからする
		ApplyEditorRequest(m_inGameEditor.Draw(MakeEditorStatus()));
	}


	app::InGameStatus DebugScene::MakeEditorStatus() const
	{
		app::InGameStatus status;
		status.isCleared = m_isCleared;
		status.respawn.name = m_respawnName;
		status.respawn.position = m_respawnPosition;
		status.startPosition = m_playerStartPosition;
		status.warpCount = m_warpCount;
		status.stageMessages = &m_stageMessages;
		return status;
	}


	void DebugScene::ApplyEditorRequest(const app::InGameEditorRequest& request)
	{
		// リプレイの再生中は、プレイヤーやステージを動かすボタンは使わない（記録とずれるため。やめるときは Back To Play）
		if (app::replay::ReplaySystem::Get().IsPlaying())
		{
			return;
		}
		// リプレイ：入力ではない操作なので、記録とずれるかもしれない印を付ける
		if (request.IsGameplayChanged())
		{
			app::replay::ReplaySystem::Get().MarkDebugEdited();
		}
		// ステージを作り直すものを先に見る（作り直したら、ほかのボタンはもう意味がない）
		if (request.IsChangeStage())
		{
			ChangeStage(request.changeStageIndex);
			return;
		}
		if (request.isReloadStage)
		{
			ReloadStage();
			return;
		}
		// ゴールに触れたのと同じ扱いにする（次のステージへ進む流れ・ゲームクリアの確認用）
		if (request.isClearStage && !m_isCleared)
		{
			m_isCleared = true;
			// 触れたゴールがないので、扉は開かずに丸く閉じるところから
			m_clearSequence.Start();
			m_player.GetPlayerController().SetEnabled(false);
			m_stageTimer.SetRunning(false);
		}
		// ステージ開始の演出をもう一度見る（その場所で。調整用）
		if (request.isReplayStart && !m_isCleared)
		{
			BeginStartSequence();
			UpdateCamera(0.0f, true);
		}
		// チェックポイント（または開始位置）へワープ：再開する場所を変えてリスタート
		if (request.isWarp)
		{
			m_respawnPosition = request.warpTo.position;
			m_respawnName = request.warpTo.name;
			RestartPlayers();
			return;
		}
		if (request.isRestart)
		{
			RestartPlayers();
		}
	}
}
