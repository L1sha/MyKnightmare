#pragma once

#include "State.h"
#include "KnightmareGame.h"
#include "StageSet.h"
#include "Replay.h"

namespace State {

	class ReplayState : public BaseState, public Singleton<ReplayState> {
		MAKE_SINGLETON(ReplayState)

	public:
		void OnEnter(void*) override;
		void OnExit() override;
		void OnKeyDown(const WPARAM wParam, const bool bRepeat) override;
		void Update() override;
		void Draw() override;

	private:
		enum class Screen {
			List,
			Playing,
			Done,
		};

		static constexpr int INTRO_FRAMES = 60;
		static constexpr int MAX_VISIBLE = 8;

		bool StartReplay(const fs::path& path);
		void StartStage(const size_t nIdx);
		bool StepFrame();
		void FinishStage();

		StageSet m_stageSet;
		std::vector<fs::path> m_vFile;
		Replay::Run m_run;
		std::unique_ptr<KnightmareGame> m_pGame;
		size_t m_nStage = 0;
		int m_nIntroLeft = 0;

		Screen m_screen = Screen::List;
		int m_nCursor = 0;
		int m_nSpeed = 1;
		bool m_bPaused = false;
		uint64_t m_tLast = 0;
		uint64_t m_nFrameAcc = 0;

		std::vector<std::string> m_vResult;
		int m_nDesync = 0;
		tstring m_sError;
	};

}
