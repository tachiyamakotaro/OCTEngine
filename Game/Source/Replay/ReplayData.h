/**
 * @file ReplayData.h
 * @brief リプレイ1本ぶんの記録（ステージ開始から、毎フレームの入力と経過時間）
 * @details ・ReplayFrame  … 1フレームぶん（経過時間・画面が切り替わり中か・入力の写し）
 *          ・ReplayEvent  … 死亡・時間切れ・クリアが何フレーム目に起きたか（その場面へ飛ぶため）
 *          ・ReplayData   … 1本ぶん（どのステージか・いつ遊んだか・フレームの並び・出来事）と、その JSON への書き方・読み方
 *
 *          リプレイは「ステージの最初から、同じ入力と同じ経過時間でもう一度動かす」ことで再現する。
 *          そのため、入力だけでなく経過時間（deltaTime）もフレームごとに残す（フレームの長さが毎回違っても同じ動きになる）。
 *          画面が切り替わり中か（SceneManager のフェード中）も残す（時間制限とステージ開始の演出が見ているため）。
 *          時間制限を手で変えたとき（デバッグの Stop Timer・+10s・Time Up など）は、そのフレームの「変えたあとの状態」も残す。
 *
 *          ファイルの形（JSON。見出しは名前付き、フレームは1行に1つの配列。ステージの JSON と同じく nlohmann で読む）
 *              {
 *                  "format": "RaySeekerReplay",
 *                  "version": 2,
 *                  "stage": { "index": 3, "name": "Stage04" },
 *                  "date": "2026/12/15 19:46:00",
 *                  "debugEdited": false,
 *                  "events": [
 *                      { "type": "death", "frame": 1520, "time": 25.341 },
 *                      { "type": "clear", "frame": 8000, "time": 133.42 }
 *                  ],
 *                  "timerChanges": [
 *                      { "frame": 300, "remaining": 175.5, "paused": true }   … 時間制限を手で変えたフレームと、変えたあとの状態（なければ空）
 *                  ],
 *                  "frameFormat": ["deltaTime", "moveX", "buttons", "isTransitioning"],
 *                  "frames": [
 *                      [0.0166667, 0, 0, 1],      … 経過時間, 左右の入力, 押しているボタン(InputAction のビット), 切り替わり中か
 *                      …
 *                  ]
 *              }
 *          フレームに名前を毎回付けると5倍くらいの大きさになるので、配列にして今までのテキストと同じくらいの大きさにしている。
 */
#pragma once
#include "Source/Input/InputSnapshot.h"
#include "Source/Timer/StageTimer.h"
#include <cstdint>
#include <ctime>
#include <istream>
#include <optional>
#include <ostream>
#include <string>
#include <vector>


namespace app
{
	namespace replay
	{
		/**
		 * @brief 1フレームぶんの記録
		 */
		struct ReplayFrame
		{
			/** 前のフレームからの時間（秒） */
			float deltaTime = 0.0f;
			/** 画面の切り替え（SceneManager のフェード）中か */
			bool isTransitioning = false;
			/** 入力 */
			input::InputSnapshot input;
			/**
			 * @brief このフレームの前に、時間制限を手で変えていたら、変えたあとの状態（変えていなければ空）
			 * @details デバッグの Stop Timer・+10s などは入力ではないので、これがないとリプレイで時間制限がずれる
			 */
			std::optional<timer::TimerManualState> timerChange;
		};


		/**
		 * @brief 記録した出来事の種類
		 */
		enum class ReplayEventType : uint8_t
		{
			Death,	//!< 死んだ
			TimeUp,	//!< 時間切れ
			Clear,	//!< ゴールした
		};


		/**
		 * @brief 記録した出来事
		 */
		struct ReplayEvent
		{
			/** 種類 */
			ReplayEventType type = ReplayEventType::Death;
			/** 何フレーム目か（0 から数える） */
			int frame = 0;
			/** ステージ開始からの時間（秒。表示用） */
			float time = 0.0f;
		};


		/**
		 * @brief リプレイ1本の要約（ファイルの一覧に出す用）
		 */
		struct ReplaySummary
		{
			/** ステージの名前 */
			std::string stageName;
			/** 遊び始めた日時 */
			std::tm recordedTime = {};
			/** 全部の時間（秒） */
			float totalTime = 0.0f;
			/** 死んだ回数 */
			int deathCount = 0;
			/** 時間切れの回数 */
			int timeUpCount = 0;
			/** ゴールまで入っているか */
			bool isCleared = false;
			/** デバッグの操作をしたか（ずれるかもしれない） */
			bool isDebugEdited = false;
		};


		/**
		 * @brief リプレイ1本ぶん
		 */
		class ReplayData
		{
		public:
			/** 1本に入れられるいちばん多いフレーム数（60fps で 30 分。これより先は記録しない） */
			static constexpr int MAX_FRAME_COUNT = 60 * 60 * 30;


		public:
			/** 空の記録 */
			ReplayData();
			/**
			 * @param stageIndex ステージの番号（StageCatalog.h の表の番号）
			 * @param stageName ステージの名前（表の name。ファイルから読むときは、この名前でステージを探す）
			 * @param recordedTime 遊び始めた日時
			 */
			ReplayData(int stageIndex, const std::string& stageName, const std::tm& recordedTime);


		public:
			// ---- 記録する ----
			/** 1フレームぶん足す（いっぱいなら何もしない） */
			void AddFrame(const ReplayFrame& frame);
			/** 今のフレーム（最後に足したフレーム）で起きた出来事を足す */
			void AddEvent(ReplayEventType type);
			/** デバッグの操作（リスタート・ワープ・つかんで動かすなど）をした（リプレイがずれるかもしれない印） */
			void MarkDebugEdited() { m_isDebugEdited = true; }


		public:
			// ---- 見る ----
			bool IsEmpty() const { return m_frames.empty(); }
			int GetFrameCount() const { return static_cast<int>(m_frames.size()); }
			/** frame 番目のフレーム（範囲外なら何もしないフレーム） */
			ReplayFrame GetFrame(int frame) const;
			/** 全部の時間（秒） */
			float GetTotalTime() const { return m_totalTime; }
			/** time 秒の所が何フレーム目か（time が先頭より前なら 0） */
			int FindFrameAtTime(float time) const;
			const std::vector<ReplayEvent>& GetEvents() const { return m_events; }
			/** 出来事（死亡・時間切れ・クリア）が1回でもあったか（ない記録はファイルにしない） */
			bool HasEvents() const { return !m_events.empty(); }
			/** ゴールまで入っているか */
			bool IsCleared() const;
			int GetStageIndex() const { return m_stageIndex; }
			const std::string& GetStageName() const { return m_stageName; }
			const std::tm& GetRecordedTime() const { return m_recordedTime; }
			bool IsDebugEdited() const { return m_isDebugEdited; }
			/** 要約（ファイルの一覧に出す用） */
			ReplaySummary Summarize() const;


		public:
			// ---- JSON ----
			/** JSON に書く */
			void WriteTo(std::ostream& out) const;
			/** JSON から読む（形が違う・版が違うときは空） */
			static std::optional<ReplayData> ReadFrom(std::istream& in);


		private:
			/** ステージの番号 */
			int m_stageIndex;
			/** ステージの名前 */
			std::string m_stageName;
			/** 遊び始めた日時 */
			std::tm m_recordedTime;
			/** フレームの並び */
			std::vector<ReplayFrame> m_frames;
			/** 出来事（起きた順） */
			std::vector<ReplayEvent> m_events;
			/** 全部の時間（秒） */
			float m_totalTime;
			/** デバッグの操作をしたか */
			bool m_isDebugEdited;
		};


		/** 出来事の種類の名前（ファイル・ImGui 用） */
		const char* ToEventName(ReplayEventType type);
	}
}
