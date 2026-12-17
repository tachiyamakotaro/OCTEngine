#pragma once
#include "Source/Actor/Character/Player/Player.h"
#include "Source/Camera/CameraEventDetector.h"
#include "Source/Camera/EventCamera.h"
#include "Source/Camera/GameCamera.h"
#include "Source/Core/IrisWipe.h"
#include "Source/Stage/Goal/ClearSequence.h"
#include "Source/Stage/Background/BackgroundRenderer.h"
#include "Source/Stage/Goal/GoalGateRenderer.h"
#include "Source/Stage/Start/StartSequence.h"
#include "Source/Input/GamePadInputDevice.h"
#include "Source/Input/InputSnapshot.h"
#include "Source/Render/DarknessRenderer.h"
#include "Source/Render/LightBeamRenderer.h"
#include "Source/Replay/ReplayData.h"
#include "Source/Scene/IScene.h"
#include "Source/Scene/InGameEditor.h"
#include "Source/Effect/GameplayEffectPlayer.h"
#include "Source/Sound/GameplaySEPlayer.h"
#include "Source/Stage/Editor/StageDebugOverlay.h"
#include "Source/Stage/Editor/StageEditor.h"
#include "Source/Stage/ColorLightRenderer.h"
#include "Source/Stage/GimmickMarkRenderer.h"
#include "Source/Stage/Mirror/MirrorOutlineRenderer.h"
#include "Source/Stage/Mural/MuralRenderer.h"
#include "Source/Stage/GimmickRenderer.h"
#include "Source/Stage/MirrorInteractor.h"
#include "Source/Stage/Stage.h"
#include "Source/Stage/StageRenderer.h"
#include "Source/Timer/StageTimer.h"
#include "Source/UI/MirrorPromptUI.h"
#include "Source/UI/ReplayIndicatorUI.h"
#include "Source/UI/TimerUI.h"
#include <optional>
#include <string>
#include <vector>


/**
 * @file DebugScene.h
 * @brief インゲーム（ステージを遊ぶシーン。デバッグ用の ImGui ウィンドウやエディタもここにある）
 */
 /**
  * @brief インゲームのシーン（ステージ1つ分のプレイ）
  * @details 持ち物
  *          ・Stage            … 地形・光・扉・氷・動く足場・暗がり・色の光・チェックポイント・ゴール
  *          ・Player           … プレイヤー
  *          ・MirrorInteractor … 反射鏡の回転・移動
  *          ・BackgroundRenderer… ステージの奥の背景（遺跡の回廊・柱の松明）と、ステージの外の黒い塗りつぶし
  *          ・StageRenderer    … 地形をモデル（Box.tkm）で描く
  *          ・GimmickRenderer  … 扉・受光器・光源・反射鏡・氷・動く足場などをモデルで描く
  *          ・LightBeamRenderer… 光源から出る光を半透明で描く（Assets/shader/lightBeam.fx）
  *          ・StageDebugOverlay… 当たり判定などを画面に重ねて描く（デバッグ用）
  *          ・StageEditor      … ImGui のステージエディタ（F1 で開閉）
  *          ・GameplaySEPlayer … プレイヤーの動き・ダメージ・ギミックの SE（ワープ・ゴールなどはこのシーンから鳴らす）
  *          ・GameplayEffectPlayer … プレイヤーの動きのエフェクト（ダッシュ・壁ジャンプの土ぼこり）。SE と同じく変化を見て出す
  *          ・StageTimer       … 時間制限（残り時間を数える。制限時間は StageCatalog.h の表）
  *          ・TimerUI          … 時間制限の表示（画面の上の真ん中。時間切れで TIME UP）
  *          ・MirrorPromptUI   … 反射鏡の近くで出すボタンの表示（回転できる鏡は LB / RB、動かせる鏡は B）
  *          ・GoalGateRenderer … ゴールの門（遺跡の扉・扉の奥の光・松明の炎）
  *          ・ClearSequence    … クリアの演出の流れ（扉が開く → 丸く閉じる → 次のステージへ）
  *          ・IrisWipe         … 丸く閉じるフェード（プレイヤーを中心に、黒い画面の丸い穴が小さくなる）
  *          ・EventCamera      … ギミックを解いた・ゴールなど、特定の場面でだけカメラを寄せる（寄る場面は CameraEventDetector が見つける）
  *          ・StartSequence    … ステージ開始の演出の流れ（小さい丸のまま待つ → 丸が開く。カメラもそれに合わせて引く）
  *          ・SnapshotInputDevice … プレイヤーが読む入力（毎フレーム、パッドの入力かリプレイの記録を入れる）
  *
  *          時間切れになると操作を止めて TIME UP を出し、少し待ってからステージを最初からやり直す。
  *
  *          ステージは StageCatalog.h の今のステージの JSON を読む（LoadStage）。
  *          ゴールに触れると扉が開き、丸く閉じるフェードで真っ暗になったら、次のステージへ移る（シーンを作り直す）。
  *          最後のステージならリザルト（ゲームクリア）へ移る。
  *
  *          プレイヤーは NewGO せずシーンが直接持ち、更新の順番をシーンが決めている。
  *          （ステージ → プレイヤー → 鏡の操作 の順にしないと、光や扉が1フレームずれるため）
  *
  *          リプレイ（ReplaySystem）：1フレームの更新を「ゲームを進める（UpdateGameplay）」と「見た目を更新する（UpdatePresentation）」に分けている。
  *          ゲームを進めるほうは、入力と経過時間を ReplayFrame でもらうだけにして、記録と同じ入力・時間なら同じ動きになるようにしている。
  *          記録中は毎フレーム1回、再生中は早送りなら何回も・一時停止なら0回進める。
  */
namespace app
{
	class DebugScene : public IScene
	{
		appScene(DebugScene);

	public:
		DebugScene();
		/** ステージを終える（リプレイの記録をファイルに書き出す） */
		~DebugScene() override;

		bool Start() override;
		void Update() override;
		void Render(RenderContext& rc) override;
		/** ゴールして、クリアの演出（扉が開く → 丸く閉じる）が終わったら次のステージへ（最後のステージならリザルトへ） */
		bool RequestScene(uint32_t& id, float& fadeTime) override;
		/** ポーズできる（ゴールしたあと・時間切れのあとはできない） */
		bool CanPause() const override { return !m_isCleared && !m_stageTimer.IsTimeUp(); }


	private:
		/** 今のステージを JSON から読む（読めたら開始位置も更新する。読めなかったら false） */
		bool LoadStage();
		/** ステージを JSON から読み直して、プレイヤーを最初の位置に戻す（読めなかったら何もしない） */
		void ReloadStage();
		/** 別のステージに切り替える（StageCatalog.h の表の番号） */
		void ChangeStage(int index);
		/**
		 * @brief プレイヤーを最後に触れたチェックポイントから再開させる
		 * @param isResetGimmicks true  … 扉・光・氷などの仕掛けも最初に戻す（F5・Warp ボタン・時間切れ）
		 *                        false … 仕掛けは今の状態のまま（落下死などで死んだとき）
		 */
		void RestartPlayers(bool isResetGimmicks = true);
		/** プレイヤーが触れたチェックポイントを再開位置にする */
		void UpdateCheckpoint();
		/** ワープに入ったら飛ばす。ゴールに触れたらクリアにする */
		void UpdateWarpAndGoal();
		/** プレイヤーを別の場所へ動かす（走る勢いはそのまま。カメラはすぐに追いつく） */
		void TeleportPlayer(const app::math::Vec2& destination);
		/**
		 * @brief デバッグ用：マウスでプレイヤーを動かす（デバッグ表示が ON のときだけ）
		 * @details ・ゲーム画面のプレイヤーを左ドラッグ … つかんで動かす（離した所から、止まった状態で落ちる）
		 *          ・Ctrl + 左クリック … クリックした所へワープ（足元がクリックした点になる）
		 *          ステージの仕掛け（扉・氷・鏡など）は今の状態のまま（チェックポイントへのワープとの違い）
		 */
		void UpdatePlayerDrag();
		/**
		 * @brief デバッグ用：画面の位置（ピクセル）から、ステージの面（z = 0）の上の位置を求める
		 * @return 求められたら true
		 */
		bool ScreenToStage(float screenX, float screenY, app::math::Vec2& outWorld) const;
		/**
		 * @brief デバッグ用：プレイヤーを foot の位置に、止まった状態で置き直す（落下の高さ・速さも消す）
		 */
		void DropPlayerAt(const app::math::Vec2& foot);
		/**
		 * @brief デバッグ用：プレイヤーをつかんでいる間のカメラ（マウスを画面の端に近づけると、その向きへカメラが動く）
		 */
		void UpdateDragCamera(float deltaTime);
		/** ステージで起きた出来事（氷が溶けきった）に合わせてエフェクトを出す */
		void UpdateStageEvents();
		/**
		 * @brief 煙を1つ出す（Mist.efk。氷の湯気）
		 * @param position 位置（XY平面 + 奥行き z）
		 * @param scale 大きさ
		 */
		void PlaySmokePuff(const Vector3& position, float scale);
		/** 今のフレームの入力と経過時間（リプレイの記録中はこれを記録する） */
		app::replay::ReplayFrame MakeLiveFrame() const;
		/**
		 * @brief ゲームを1回進める（ステージ・プレイヤー・鏡・ゴール・SE・カメラの演出・時間制限・リスタート・カメラ）
		 * @param frame 入力と経過時間（記録中は今のフレーム、リプレイの再生中は記録したフレーム）
		 * @param isPlayerDragEnabled マウスでプレイヤーを動かせるか（デバッグ表示が ON で、リプレイの再生中でないとき）
		 */
		void UpdateGameplay(const app::replay::ReplayFrame& frame, bool isPlayerDragEnabled);
		/**
		 * @brief 見た目を更新する（地形・ギミック・背景・暗がり・ボタンの表示・丸く閉じるフェード。ゲームの動きには影響しない）
		 * @param deltaTime このフレームにゲームを進めた時間（早送りなら何回分かの合計、一時停止なら 0）
		 */
		void UpdatePresentation(float deltaTime);
		/** 死亡・落下を見てリスタートする */
		void UpdateRestart(float deltaTime);
		/** 奈落に落ちたか（死亡判定の範囲に触れた・KILL_Y より下まで落ちた） */
		bool IsInPit() const;
		/** 時間制限を進めて、時間切れなら TIME UP を出し、少し待ってステージを最初からやり直す */
		void UpdateTimer(float deltaTime, bool isTransitioning);
		/** ステージの制限時間で、時間制限を最初から数え直す */
		void StartTimer();
		/** カメラを動かす */
		void UpdateCamera(float deltaTime, bool isImmediate);
		/** ステージ開始の演出を始める（小さい丸・寄ったカメラ・操作できない状態にする） */
		void BeginStartSequence();
		/** ステージ開始の演出の時間を進める（丸が開き始めたら、カメラを引き始めて操作できるようにする） */
		void UpdateStartSequence(float deltaTime, bool isTransitioning);
		/** カメラの演出で寄っている間はプレイヤーを動けなくし、引き始めたら動けるように戻す */
		void UpdateCameraLock();
		/**
		 * @brief プレイヤーと、プレイヤーが動かす物（反射鏡）を更新する
		 * @details カメラがギミックに寄っている間は呼ばない（プレイヤーはその場で止まる）
		 */
		void UpdatePlayerActions(float deltaTime, bool isPlayerDragEnabled);
		/** ImGui で調整したパラメーターをプレイヤーに反映する */
		void ApplyTuning();
		/** F1 / F2 などのキー操作 */
		void UpdateHotkeys();
		/** ImGui の描画 */
		void DrawImGui();
		/** デバッグウィンドウに表示する今の状態 */
		app::InGameStatus MakeEditorStatus() const;
		/** デバッグウィンドウで押されたボタンの処理をする */
		void ApplyEditorRequest(const app::InGameEditorRequest& request);


	private:
		/** 入力（パッド） */
		app::input::GamePadInputDevice m_inputDevice;
		/** プレイヤーが読む入力（毎フレーム、パッドの入力かリプレイの記録を入れる） */
		app::input::SnapshotInputDevice m_frameInput;
		/** ステージ */
		app::stage::Stage m_stage;
		/** プレイヤー */
		app::actor::Player m_player;
		/** 反射鏡の操作 */
		app::stage::MirrorInteractor m_mirrorInteractor;
		/** ステージの奥の背景の描画 */
		app::stage::BackgroundRenderer m_backgroundRenderer;
		/** 地形の描画 */
		app::stage::StageRenderer m_stageRenderer;
		/** ギミックの描画 */
		app::stage::GimmickRenderer m_gimmickRenderer;
		/** ギミックの印（受光器の電球マーク・回せる鏡の歯車・動かせる鏡のレール） */
		app::stage::GimmickMarkRenderer m_gimmickMarkRenderer;
		/** 反射鏡の縁取り（半透明。暗がりの前に描く） */
		app::stage::MirrorOutlineRenderer m_mirrorOutlineRenderer;
		/** 壁画（ステージの奥に残った壁と、そこに描かれた操作の絵） */
		app::stage::MuralRenderer m_muralRenderer;
		/** 光の描画（半透明） */
		app::render::LightBeamRenderer m_lightBeamRenderer;
		/** 色の光のギミック（色センサー・扉の色の印・色の付いた光源）の描画 */
		app::stage::ColorLightRenderer m_colorLightRenderer;
		/** 暗がりの描画（半透明。光の前に描く） */
		app::render::DarknessRenderer m_darknessRenderer;
		/** デバッグ表示 */
		app::stage::StageDebugOverlay m_overlay;
		/** ステージエディタ */
		app::stage::StageEditor m_stageEditor;
		/** インゲームの SE */
		app::GameplaySEPlayer m_sePlayer;
		/** インゲームのエフェクト（プレイヤーの動きの土ぼこり） */
		app::effect::GameplayEffectPlayer m_effectPlayer;
		/** 時間制限 */
		app::timer::StageTimer m_stageTimer;
		/** 時間制限の表示 */
		app::ui::TimerUI m_timerUI;
		/**
		 * @brief 前のフレームでゲームを進め終わったときの、時間制限の手で変えられる状態
		 * @details 次のフレームまでに変わっていたら、デバッグで手で変えたということなので、リプレイに残す。
		 *          空のとき（記録を始めた最初のフレーム）は、今の状態を必ず残す（再生を始めたときに、時間制限を記録したときと同じにするため）
		 */
		std::optional<app::timer::TimerManualState> m_timerStateAfterStep;
		/** リプレイの再生中に出す「● リプレイ中」 */
		app::ui::ReplayIndicatorUI m_replayIndicatorUI;
		/** 反射鏡のインタラクト表示（LB / RB で回転 / B で移動） */
		app::ui::MirrorPromptUI m_mirrorPromptUI;
		/** ゴールの門の描画 */
		app::stage::GoalGateRenderer m_goalGateRenderer;
		/** クリアの演出の流れ */
		app::stage::ClearSequence m_clearSequence;
		/** ステージ開始の演出の流れ */
		app::stage::StartSequence m_startSequence;
		/** 丸く閉じるフェード */
		app::core::IrisWipe m_irisWipe;

		/** プレイヤーの開始位置 */
		app::math::Vec2 m_playerStartPosition;
		/** 死んだとき・リスタートしたときに再開する位置（チェックポイントに触れると変わる） */
		app::math::Vec2 m_respawnPosition;
		/** ステージの読み込みのメッセージ（失敗の理由・飛ばしたギミック） */
		std::vector<std::string> m_stageMessages;
		/** 最後に触れたチェックポイントの名前（表示用。なければ空） */
		std::string m_respawnName;
		/** ギミックが見るプレイヤーの体（暗がりの足場・動く足場・手前の壁が使う。毎フレーム使い回す入れ物） */
		std::vector<app::math::Rect> m_stageBodies;

		/** カメラ（追従・全体表示・投影の設定） */
		app::camera::GameCamera m_gameCamera;
		/** 特定の場面でだけカメラを寄せる演出 */
		app::camera::EventCamera m_eventCamera;
		/** ステージのギミックの変化から、カメラが寄る場面を見つける */
		app::camera::CameraEventDetector m_cameraEventDetector;
		/** デバッグウィンドウ「Game (F2)」（カメラなどの調整の ImGui はここにまとめた） */
		app::InGameEditor m_inGameEditor;

		/** 死んでからの時間 */
		float m_deadTimer;
		/** ゴールしたか */
		bool m_isCleared;
		/** ワープした回数（確認用） */
		int m_warpCount;
		/** デバッグ用：マウスでプレイヤーをつかんでいるか */
		bool m_isDraggingPlayer;
		/** デバッグ用：つかんだ点から足元までのずれ（つかんだ瞬間にプレイヤーが飛ばないように） */
		app::math::Vec2 m_dragGrabOffset;
		/** デバッグ用：つかんでいる間にカメラが見る位置（画面の端にマウスを近づけると動く） */
		app::math::Vec2 m_dragCameraTarget;
		/** 時間切れになってからの時間（TIME UP を見せてからやり直す） */
		float m_timeUpTimer;
		/** 今の死亡をプレイログに記録したか（1回の死亡で1回だけ記録するため） */
		bool m_isDeathLogged;
		/** カメラの演出でプレイヤーを動けなくしているか（前のフレームの状態。変わったときだけ操作を切り替える） */
		bool m_isCameraLocking;
	};
}
