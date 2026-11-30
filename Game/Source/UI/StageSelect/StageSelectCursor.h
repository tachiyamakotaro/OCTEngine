/**
 * @file StageSelectCursor.h
 * @brief ステージセレクトで、どのステージを選んでいるか（計算だけ。画像は持たない）
 * @details ページはない。全部のステージを1列に並べて、その中の1つを選ぶ。
 *            ・左右 … 1つずつ（最後のステージの次は最初のステージ。逆も。長押しでのくり返しは StageSelectMenu が HoldRepeater でする）
 *            ・長押しのくり返しでは MoveWithinEnds を使い、STAGE 1 と FINAL で止める（回り込むのは押し直したときだけ）
 *          ステージの数は StageCatalog の STAGE_COUNT から受け取るので、ステージを足したり減らしたりしても、ここは直さなくてよい。
 *          札をどこにどの大きさで置くか（横に流れる見た目）は StageCarousel。
 */
#pragma once


namespace app
{
	namespace ui
	{
		/**
		 * @brief ステージセレクトのカーソル（選んでいるステージ）
		 */
		class StageSelectCursor
		{
		public:
			/**
			 * @param stageCount ステージの数（StageCatalog の STAGE_COUNT）
			 */
			explicit StageSelectCursor(int stageCount);

			/** そのステージを選ぶ（範囲外なら一番近いステージ） */
			void Select(int stageIndex);
			/**
			 * @brief 1つ左・右のステージへ動かす（最後のステージの次は最初のステージ。逆も）
			 * @param step +1 で右、-1 で左
			 * @return 動いたら true（ステージが1つしかないときは false）
			 */
			bool Move(int step);
			/**
			 * @brief 端を越えずに動かす（越えるときは動かない）
			 * @param step +1 で右、-1 で左
			 * @return 動いたら true（最後のステージで右、最初のステージで左のときは false）
			 */
			bool MoveWithinEnds(int step);

			/** 選んでいるステージ（StageCatalog の表の番号） */
			int GetSelectedStage() const { return m_selected; }
			/** ステージの数 */
			int GetStageCount() const { return m_stageCount; }


		private:
			/** ステージの数 */
			int m_stageCount;
			/** 選んでいるステージ */
			int m_selected;
		};
	}
}
