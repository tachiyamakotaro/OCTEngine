/**
 * @file ReplaySystem.h
 * @brief リプレイの記録と再生（ステージの最初から、記録した入力と経過時間でもう一度動かす）
 * @details 流れ
 *          ・ふつうに遊ぶとき（記録）
 *              DebugScene::Start で BeginStage → 毎フレーム NextFrame(今の入力) で記録
 *              → 死亡・時間切れ・クリアのたびに RecordEvent でファイルに書き出す（同じ記録は同じファイルに書き直す）
 *              → シーンが消えるとき EndStage で最後まで書き直す
 *              出来事が1回もない記録（ステージに入ってすぐリプレイを見た・何もせずタイトルへ戻った など）はファイルにしない
 *          ・リプレイを見るとき（再生）
 *              ReplayEditor のボタン → PlayCurrentRecording など（ここで再生する記録を予約し、シーンの作り直しを頼む）
 *              → DebugScene がシーンを作り直す（RequestScene が IsRestartRequested を見る）
 *              → 新しい DebugScene::Start の BeginStage で再生が始まる → 毎フレーム NextFrame が記録したフレームを返す
 *
 *          DebugScene は毎フレーム
 *              for (GetStepCount() 回) { const ReplayFrame frame = NextFrame(今のフレーム); ゲームを frame で1回進める; }
 *          とするだけで、記録中か再生中かを気にしなくてよい（記録中はいつも1回、再生中は早送り・一時停止で回数が変わる）。
 *
 *          シーンはステージごとに作り直されるので、記録はシーンではなくここに持つ（PlayLog と同じ）。
 *          Game::Start で作り、Game のデストラクタで消す。
 *          何を記録するかは ReplayData、どのファイルに書くかは ReplayFile が持つ。
 */
#pragma once
#include "Source/Replay/ReplayData.h"
#include "Source/Replay/ReplayFile.h"
#include <optional>
#include <string>


namespace app
{
	namespace replay
	{
		/**
		 * @brief 今どちらをしているか
		 */
		enum class ReplayMode : uint8_t
		{
			Idle,		//!< インゲームの外
			Recording,	//!< ふつうに遊んでいて、記録している
			Playing,	//!< リプレイを再生している
		};


		/**
		 * @brief リプレイの記録と再生
		 */
		class ReplaySystem
		{
		public:
			// ---- インゲーム（DebugScene）から ----
			/**
			 * @brief ステージを始めた（再生が予約されていれば再生、なければ記録を始める）
			 * @param stageIndex ステージの番号（StageCatalog.h の表の番号）
			 * @param stageName ステージの名前（表の name）
			 */
			void BeginStage(int stageIndex, const std::string& stageName);
			/** ステージを終えた（記録していたら「前のステージの記録」として残す。出来事があればファイルも最後まで書き直す） */
			void EndStage();
			/** このフレームにゲームを何回進めるか（記録中は 1。再生中は早送りで増え、一時停止・終わったら 0） */
			int GetStepCount() const;
			/**
			 * @brief ゲームを1回進める分のフレームをもらう
			 * @param liveFrame 今のフレーム（今の入力・経過時間）。記録中はこれを記録して、そのまま返す
			 * @return 記録中は liveFrame、再生中は記録したフレーム
			 */
			ReplayFrame NextFrame(const ReplayFrame& liveFrame);
			/** 出来事（死亡・時間切れ・クリア）が起きた（記録中だけ残して、ここまでをファイルに書き出す） */
			void RecordEvent(ReplayEventType type);
			/** デバッグの操作をした（記録中だけ。リプレイがずれるかもしれない印を付ける） */
			void MarkDebugEdited();
			/** シーンの作り直しを頼まれているか（DebugScene::RequestScene が見る） */
			bool IsRestartRequested() const { return m_isRestartRequested; }


		public:
			// ---- 再生の操作（ReplayEditor から）----
			/** 今のステージの、ここまでの記録を最初から再生する（再生中なら、もう一度最初から） */
			void PlayCurrentRecording();
			/** 前のステージの記録を再生する */
			void PlayLastRecording();
			/**
			 * @brief ファイルの記録を再生する
			 * @return 読めたら true
			 */
			bool PlayFile(const std::filesystem::path& path);
			/** 再生をやめて、ふつうに遊ぶ（ステージの最初から） */
			void StopPlayback();
			/** 再生の速さ（1 / 2 / 4 / 8 倍） */
			void SetSpeed(int speed);
			int GetSpeed() const { return m_speed; }
			/** 一時停止 */
			void SetPaused(bool isPaused) { m_isPaused = isPaused; }
			bool IsPaused() const { return m_isPaused; }
			/** 一時停止して、1フレームだけ進める */
			void StepOneFrame();
			/** 出来事の少し前へ飛ぶ（前に戻るときは、シーンを作り直して最初から早送りする） */
			void JumpToEvent(const ReplayEvent& event);
			/** 記録の frame 番目へ飛ぶ */
			void JumpToFrame(int frame);


		public:
			// ---- 表示用（ReplayEditor から）----
			ReplayMode GetMode() const { return m_mode; }
			bool IsPlaying() const { return m_mode == ReplayMode::Playing; }
			/** 記録中の記録 */
			const ReplayData& GetRecording() const { return m_recording; }
			/** 前のステージの記録（なければ空） */
			const ReplayData& GetLastRecording() const { return m_lastRecording; }
			/** 再生中の記録 */
			const ReplayData& GetPlayback() const { return m_playback; }
			/** 再生した位置（フレーム） */
			int GetPlayedFrame() const { return m_cursor; }
			/** 再生した位置（秒） */
			float GetPlayedTime() const { return m_playedTime; }
			/** 最後まで再生したか */
			bool IsFinished() const { return IsPlaying() && m_cursor >= m_playback.GetFrameCount(); }
			/** 早送りで飛んでいる途中か */
			bool IsJumping() const { return m_jumpFrame > m_cursor; }
			/** リプレイのファイル（一覧を出すため） */
			const ReplayFile& GetFile() const { return m_file; }


		public:
			/** インスタンスを作成（Game::Start で呼ぶ） */
			static void CreateInstance()
			{
				if (m_instance == nullptr)
				{
					m_instance = new ReplaySystem();
				}
			}
			/** インスタンスを取得 */
			static ReplaySystem& Get() { return *m_instance; }
			/** 作られているか */
			static bool IsCreated() { return m_instance != nullptr; }
			/** インスタンスを削除 */
			static void DestroyInstance()
			{
				delete m_instance;
				m_instance = nullptr;
			}


		private:
			ReplaySystem();
			~ReplaySystem() = default;
			ReplaySystem(const ReplaySystem&) = delete;
			ReplaySystem& operator=(const ReplaySystem&) = delete;

			/**
			 * @brief 次のステージ開始で再生するように予約して、シーンの作り直しを頼む
			 * @param data 再生する記録（そのステージに切り替える）
			 * @param jumpFrame 始まったらすぐ早送りで飛ぶフレーム（-1 なら飛ばない）
			 */
			void ReservePlayback(const ReplayData& data, int jumpFrame);
			/** 記録中の記録をファイルに書く（はじめは新しいファイル、2回目からは同じファイルを書き直す） */
			void SaveRecording();


		private:
			/** 今どちらをしているか */
			ReplayMode m_mode;
			/** 記録中の記録 */
			ReplayData m_recording;
			/** 記録中の記録を書いたファイル（まだ書いていなければ空） */
			std::filesystem::path m_recordingPath;
			/** 前のステージの記録 */
			ReplayData m_lastRecording;
			/** 再生中の記録 */
			ReplayData m_playback;
			/** 次のステージ開始で再生する記録 */
			std::optional<ReplayData> m_reservedPlayback;
			/** 次のステージ開始で再生したら、すぐ飛ぶフレーム（-1 なら飛ばない） */
			int m_reservedJumpFrame;
			/** シーンの作り直しを頼んでいるか */
			bool m_isRestartRequested;
			/** 再生した位置（フレーム） */
			int m_cursor;
			/** 再生した位置（秒） */
			float m_playedTime;
			/** 早送りで飛ぶ先のフレーム（-1 なら飛ばない） */
			int m_jumpFrame;
			/** 再生の速さ（1フレームにゲームを何回進めるか） */
			int m_speed;
			/** 一時停止しているか */
			bool m_isPaused;
			/** 一時停止中に1フレームだけ進めるか */
			bool m_isStepRequested;
			/** ファイル */
			ReplayFile m_file;

			/** シングルトンインスタンス */
			static ReplaySystem* m_instance;
		};
	}
}
