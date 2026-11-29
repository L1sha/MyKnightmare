#include "stdafx.h"
#include "State_Game.h"
#include "State_Title.h"
#include "Record.h"
#include "App.h"
#include "UI.h"
#include "Paths.h"
#include "Sound.h"
#include "Sprites.h"

namespace State {

	void GameState::OnEnter(void* pParam) {
		m_pGame = nullptr;
		m_overlay = Overlay::None;
		m_nCursor = 0;
		m_sError.clear();

		if (!m_stageSet.LoadFromDir(Path::GetMapDefaultDir(), _T("Stage"), &m_sError)) {
			m_overlay = Overlay::Error;
			return;
		}

		const int nStage = pParam ? *static_cast<int*>(pParam) : 1;
		m_nStartStageIdx = std::clamp(nStage, 1, m_stageSet.GetCount());
		StartRun(m_nStartStageIdx);
	}

	void GameState::OnExit() {
		FinishRun();
		m_pGame = nullptr;
		Sound::StopAll();
		if (m_nDebugSpeed != 1) {
			m_nDebugSpeed = 1;
			Sound::SetEnabled(true);
		}
	}

	void GameState::StartRun(const int nStageIdx) {
		m_run = RunState{};
		m_tStart = GetTickCount64();
		m_nFrameDone = 0;
		m_replay = Replay::Run{};
		m_replay.bGodMode = KnightmareGame::GetGodModeDefault();
		m_bStageOpen = false;
		m_bReplaySaved = false;
		Sound::PlayBgm(Sound::Music::GameStart, false);
		StartStage(nStageIdx, NEW_GAME_INTRO_FRAMES);
	}

	void GameState::StartStage(const int nStageIdx, const int nIntroFrames) {
		m_nStageIdx = nStageIdx;
		// 비밀 출구는 이 스테이지를 한 번 깬 적이 있어야 심어진다
		const bool bExitEnabled = Record::GetReachedStage() > nStageIdx;
		m_pGame = std::make_unique<KnightmareGame>(m_stageSet.GetStage(nStageIdx), nStageIdx, m_run, bExitEnabled);

		Replay::StageRecord rec;
		rec.nStageIdx = nStageIdx;
		rec.bExitEnabled = bExitEnabled;
		rec.start = m_run;
		m_replay.vStage.push_back(std::move(rec));
		m_bStageOpen = true;

		// 이전 스테이지에서 누르고 있던 키의 키다운 입력 이벤트 생성
		for (const int nVK : { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, VK_SPACE, static_cast<int>('Z') }) {
			if (GetKeyState(nVK) & 0x8000)
				m_pGame->OnKeyDown(static_cast<WPARAM>(nVK), false);
		}

		m_screen = Screen::Intro;
		m_nIntroLeft = nIntroFrames;
		m_overlay = Overlay::None;
		m_nCursor = 0;
		Record::ReachStage(nStageIdx);
	}

	void GameState::CloseStageRecord(const bool bEnded) {
		if (!m_bStageOpen || !m_pGame || m_replay.vStage.empty())
			return;
		Replay::StageRecord& rec = m_replay.vStage.back();
		rec.lInput = m_pGame->GetInputList();
		rec.end = m_pGame->GetRunState();
		rec.nTicks = m_pGame->GetTick();
		rec.bCleared = bEnded && m_pGame->IsCleared();
		rec.nWarpStage = m_pGame->GetWarpStage();
		m_bStageOpen = false;
	}

	void GameState::SaveReplay() {
		if (m_bReplaySaved || m_replay.vStage.empty())
			return;
		// 한 틱도 돌지 않은 마지막 스테이지는 뺀다
		if (m_replay.vStage.back().nTicks == 0 && m_replay.vStage.back().lInput.empty())
			m_replay.vStage.pop_back();
		fs::path path;
		Replay::Save(m_replay, &path);
		m_bReplaySaved = true;
	}

	void GameState::FinishRun() {
		// 판이 끝나거나 그만둘 때 리플레이와 기록 저장
		CloseStageRecord(false);
		SaveReplay();
		Record::Save();
	}

	void GameState::OpenPause() {
		m_overlay = Overlay::Pause;
		m_nCursor = 0;
		m_tPauseStart = GetTickCount64();
		if (m_pGame) {
			m_pGame->ReleaseAllKeys();
			if (m_screen == Screen::Playing)
				m_pGame->ReserveInput(m_pGame->GetTick(), Input::PauseIn);
		}
		Sound::SetPaused(true);
		Sound::PlayEffect(Sound::Se::Pause);
	}

	void GameState::ClosePause() {
		m_tStart += (GetTickCount64() - m_tPauseStart);
		m_overlay = Overlay::None;
		if (m_pGame && m_screen == Screen::Playing)
			m_pGame->ReserveInput(m_pGame->GetTick(), Input::PauseOut);
		Sound::PlayEffect(Sound::Se::Pause);
		Sound::SetPaused(false);
	}

	void GameState::OnFocusLost() {
		if (m_screen == Screen::Playing && m_overlay == Overlay::None)
			OpenPause();
		else if (m_pGame && m_screen != Screen::Ending && m_screen != Screen::GameOver)
			m_pGame->ReleaseAllKeys();
	}

	void GameState::OnKeyDown(const WPARAM wParam, const bool bRepeat) {
		if (m_overlay == Overlay::Error) {
			if (!bRepeat && (wParam == VK_RETURN || wParam == VK_ESCAPE))
				ChangeState(TitleState::GetInstance());
			return;
		}

		if (m_overlay == Overlay::Pause) {
			const int nCount = static_cast<int>(PauseSelectIdx::Count);
			switch (wParam) {
			case VK_UP:
				m_nCursor = (m_nCursor + nCount - 1) % nCount;
				break;
			case VK_DOWN:
				m_nCursor = (m_nCursor + 1) % nCount;
				break;
			case VK_RETURN:
				if (!bRepeat)
					OnOverlaySelect();
				break;
			case VK_ESCAPE:
				if (!bRepeat)
					ClosePause();
				break;
			default:
				break;
			}
			return;
		}

#ifdef _DEBUG
		// F7: 배속 모드 1 -> 2 -> 4 -> 8 -> 1
		if (wParam == VK_F7 && !bRepeat) {
			SetPlaySpeed((m_nDebugSpeed >= 8) ? 1 : m_nDebugSpeed * 2);
			return;
		}
#endif
		switch (m_screen) {
		case Screen::Intro:
		case Screen::Playing:
			if (wParam == VK_ESCAPE) {
				if (!bRepeat && m_screen == Screen::Playing)
					OpenPause();
				return;
			}
			if (m_pGame)
				m_pGame->OnKeyDown(wParam, bRepeat);
			break;
		default:
			if (!bRepeat && wParam == VK_ESCAPE)
				ChangeState(TitleState::GetInstance());
			break;
		}
	}

	void GameState::OnKeyUp(const WPARAM wParam) {
		if (m_pGame && (m_screen == Screen::Intro || m_screen == Screen::Playing))
			m_pGame->OnKeyUp(wParam);
	}

	void GameState::OnOverlaySelect() {
		switch (static_cast<PauseSelectIdx>(m_nCursor)) {
		case PauseSelectIdx::Resume:
			ClosePause();
			break;
		case PauseSelectIdx::Retry:
			FinishRun();
			Sound::SetPaused(false);
			StartRun(m_nStartStageIdx);
			break;
		case PauseSelectIdx::Menu:
			ChangeState(TitleState::GetInstance());
			break;
		default:
			break;
		}
	}

	int GameState::GetPlaySpeed() const {
		return m_nDebugSpeed;
	}

	void GameState::SetPlaySpeed(const int nSpeed) {
		m_nDebugSpeed = nSpeed;
		m_tStart = GetTickCount64() - m_nFrameDone * 1000 / (TPS * static_cast<uint64_t>(nSpeed));
		// 배속 중에는 소리를 끈다
		Sound::SetEnabled(nSpeed == 1);
		if (nSpeed == 1 && m_pGame && m_screen == Screen::Playing)
			m_pGame->PlayStageMusic();
	}

	void GameState::Update() {
		if (!m_pGame || m_overlay != Overlay::None)
			return;

		const uint64_t nSpeed = static_cast<uint64_t>(GetPlaySpeed());
		const uint64_t tCur = GetTickCount64();
		uint64_t nTarget = (tCur - m_tStart) * TPS * nSpeed / 1000;
		if (nTarget > m_nFrameDone + TPS / 4 * nSpeed) {
			m_tStart = tCur - m_nFrameDone * 1000 / (TPS * nSpeed);
			nTarget = m_nFrameDone + 1;
		}
		while (m_nFrameDone < nTarget) {
			++m_nFrameDone;
			if (!StepFrame())
				break;
		}
	}

	bool GameState::StepFrame() {
		switch (m_screen) {
		case Screen::Intro:
			if (--m_nIntroLeft <= 0)
				m_screen = Screen::Playing;
			return true;
		case Screen::GameOver:
			if (--m_nIntroLeft <= 0) {
				ChangeState(TitleState::GetInstance());
				return false;
			}
			return true;
		case Screen::Ending:
			if (m_ending.Update()) {
				ChangeState(TitleState::GetInstance());
				return false;
			}
			return true;
		default:
			break;
		}

		m_pGame->Update();
		if (!m_pGame->IsEnded())
			return true;

		m_run = m_pGame->GetRunState();
		Record::SubmitScore(m_run.nScore);
		CloseStageRecord(true);

		// 스테이지 클리어
		if (m_pGame->IsCleared()) {
			m_nNextStageIdx = (m_pGame->GetWarpStage() > 0) ? m_pGame->GetWarpStage() : m_nStageIdx + 1;
			const int nWait = std::max(0, B7_FRAMES - static_cast<int>(m_pGame->GetFramesSinceB7()));
			if (m_nNextStageIdx > m_stageSet.GetCount()) {
				FinishRun();
				m_screen = Screen::Ending;
				m_ending.Start(nWait);
				return true;
			}
			Record::ReachStage(m_nNextStageIdx);
			StartStage(m_nNextStageIdx, nWait);
			return true;
		}

		// 게임 오버
		FinishRun();
		m_screen = Screen::GameOver;
		m_nIntroLeft = GAME_OVER_FRAMES;
		Sound::PlayBgm(Sound::Music::GameOver, false);
		return true;
	}

	void GameState::Draw() {
		if (m_overlay == Overlay::Error) {
			UI::MenuBox(_T("ERROR"), { _T("OK") }, 0, true, { m_sError });
			return;
		}
		if (!m_pGame)
			return;

		switch (m_screen) {
		case Screen::Intro: {
			m_pGame->Draw({ 0, 0 });
			Render::FillRect({ 0, 0, VIEW_W, VIEW_H }, COLOR_BG);
			TCHAR sz[32];
			_stprintf_s(sz, 32, _T("STAGE %02d"), m_nStageIdx);
			Sprites::DrawMsxText(12 * TILE_SIZE, 9 * TILE_SIZE, sz);
			break;
		}
		case Screen::GameOver:
			Render::FillRect({ 0, 0, VIEW_W, VIEW_H + HUD_H }, COLOR_BG);
			Sprites::DrawMsxText(11 * TILE_SIZE, 9 * TILE_SIZE, _T("GAME  OVER"));
			m_pGame->DrawHud({ 0, 0 }, m_nStageIdx);
			break;
		case Screen::Ending:
			m_ending.Draw(*m_pGame);
			break;
		default:
			m_pGame->Draw({ 0, 0 });
			break;
		}

		if (m_nDebugSpeed > 1) {
			TCHAR sz[16];
			_stprintf_s(sz, 16, _T("x%d"), m_nDebugSpeed);
			Render::Text(VIEW_W - 20, 2, sz, COLOR_TEXT_WARN);
		}
		if (m_overlay == Overlay::Pause)
			UI::MenuBox(_T("PAUSED"), { _T("RESUME"), _T("RETRY"), _T("MENU") }, m_nCursor, true);
	}

}
