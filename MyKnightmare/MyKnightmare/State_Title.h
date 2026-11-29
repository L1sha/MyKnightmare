#pragma once

#include "State.h"
#include "StageSet.h"

namespace State {

	class TitleState : public BaseState, public Singleton<TitleState> {
		MAKE_SINGLETON(TitleState)

	public:
		void OnEnter(void* pParam) override;
		void OnKeyDown(const WPARAM wParam, const bool bRepeat) override;
		void Draw() override;

	private:
		enum class TitleSelectIdx {
			Start = 0,
#ifdef _DEBUG
			StageSelect, // 디버그 전용
#endif
			Replay,
			ResetRecord,
			Exit,
			Count
		};

		int m_nCursor = 0;
#ifdef _DEBUG
		StageSet m_stageSet;
		bool m_bStagePopup = false;		// 디버그 전용 스테이지 선택 팝업
		int m_nStageCursor = 0;
#endif
		bool m_bConfirmReset = false;   // "RESET RECORD" 확인 팝업
		int m_nConfirmCursor = 0;
	};

}
