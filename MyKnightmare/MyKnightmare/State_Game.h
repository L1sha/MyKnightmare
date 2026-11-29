#pragma once

#include "State.h"
#include "KnightmareGame.h"
#include "StageSet.h"
#include "Ending.h"
#include "Replay.h"

namespace State {

	class GameState : public BaseState, public Singleton<GameState> {
		MAKE_SINGLETON(GameState)

	public:
		void OnEnter(void* pParam) override;
		void OnExit() override;
		void OnKeyDown(const WPARAM wParam, const bool bRepeat) override;
		void OnKeyUp(const WPARAM wParam) override;
		void OnFocusLost() override;
		void Update() override;
		void Draw() override;

	private:
		// 스테이지 입장
		static constexpr int B7_FRAMES = 390;
		static constexpr int NEW_GAME_INTRO_FRAMES = 322;
		// 게임 오버
		static constexpr int GAME_OVER_FRAMES = 304;

		enum class Screen {
			Intro,
			Playing,
			GameOver,
			Ending,
		};
		enum class Overlay {
			None = -1,
			Begin = 0,
			Pause = Begin,
			Error,
			End,
			Count = End,
		};
		enum class PauseSelectIdx {
			Resume = 0,
			Retry,
			Menu,
			Count,
		};

		void StartRun(const int nStageIdx);
		void StartStage(const int nStageIdx, const int nIntroFrames);
		bool StepFrame();
		void OpenPause();
		void ClosePause();
		void OnOverlaySelect();
		void SetPlaySpeed(const int nSpeed);
		int GetPlaySpeed() const;
		void CloseStageRecord(const bool bEnded);
		void SaveReplay();
		void FinishRun();

		StageSet m_stageSet;
		std::unique_ptr<KnightmareGame> m_pGame;
		RunState m_run;
		int m_nStageIdx = 1;
		int m_nNextStageIdx = 2;
		int m_nStartStageIdx = 1;

		Screen m_screen = Screen::Intro;
		Overlay m_overlay = Overlay::None;
		int m_nCursor = 0;
		tstring m_sError;

		uint64_t m_tStart = 0;
		uint64_t m_nFrameDone = 0;
		int m_nIntroLeft = 0;
		uint64_t m_tPauseStart = 0;
		int m_nDebugSpeed = 1;

		Ending m_ending;
		Replay::Run m_replay;
		bool m_bStageOpen = false;
		bool m_bReplaySaved = false;
	};

}
