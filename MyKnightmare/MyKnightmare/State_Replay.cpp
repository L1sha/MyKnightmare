#include "stdafx.h"
#include "State_Replay.h"
#include "State_Title.h"
#include "Paths.h"
#include "Sound.h"
#include "Sprites.h"
#include "UI.h"

namespace State {

	void ReplayState::OnEnter(void*) {
		m_pGame = nullptr;
		m_screen = Screen::List;
		m_nCursor = 0;
		m_nSpeed = 1;
		m_bPaused = false;
		m_sError.clear();
		m_vResult.clear();
		m_nDesync = 0;

		if (!m_stageSet.LoadFromDir(Path::GetMapDefaultDir(), _T("Stage"), &m_sError))
			return;
		m_vFile = Replay::List();
	}

	void ReplayState::OnExit() {
		m_pGame = nullptr;
		Sound::SetEnabled(true);
		Sound::StopAll();
	}

	bool ReplayState::StartReplay(const fs::path& path) {
		if (!Replay::Load(path, m_run)) {
			m_sError = _T("BAD REPLAY FILE");
			return false;
		}
		m_vResult.clear();
		m_nDesync = 0;
		KnightmareGame::SetGodModeDefault(m_run.bGodMode);
		Sound::SetEnabled(m_nSpeed == 1);
		m_screen = Screen::Playing;
		m_tLast = GetTickCount64();
		m_nFrameAcc = 0;
		StartStage(0);
		return true;
	}

	void ReplayState::StartStage(const size_t nIdx) {
		m_nStage = nIdx;
		const Replay::StageRecord& rec = m_run.vStage[nIdx];
		m_pGame = std::make_unique<KnightmareGame>(m_stageSet.GetStage(rec.nStageIdx), rec.nStageIdx, rec.start, rec.bExitEnabled);
		m_pGame->LoadInputs(rec.lInput);
		m_nIntroLeft = INTRO_FRAMES;
	}

	void ReplayState::FinishStage() {
		// 기록과 같은 틱에 같은 상태로 끝났는지
		const Replay::StageRecord& rec = m_run.vStage[m_nStage];
		const RunState& got = m_pGame->GetRunState();
		const bool bOk = Replay::SameState(got, rec.end) && m_pGame->GetTick() == rec.nTicks && (!rec.bCleared || m_pGame->IsCleared());
		char sz[256];
		sprintf_s(sz, "stage %d: %s ticks %llu/%llu state [%s] expected [%s]", rec.nStageIdx, bOk ? "OK" : "DESYNC",
			static_cast<unsigned long long>(m_pGame->GetTick()), static_cast<unsigned long long>(rec.nTicks),
			Replay::Describe(got).c_str(), Replay::Describe(rec.end).c_str());
		m_vResult.push_back(sz);
		if (!bOk)
			++m_nDesync;
	}

	bool ReplayState::StepFrame() {
		if (m_nIntroLeft > 0) {
			--m_nIntroLeft;
			return true;
		}
		const Replay::StageRecord& rec = m_run.vStage[m_nStage];
		const bool bEnded = rec.bCleared || rec.end.nLives <= 0;
		const uint64_t nLimit = bEnded ? rec.nTicks + 1 : rec.nTicks;
		if (!m_pGame->IsEnded() && m_pGame->GetTick() < nLimit)
			m_pGame->Update();
		if (!m_pGame->IsEnded() && m_pGame->GetTick() < nLimit)
			return true;

		FinishStage();
		if (m_nStage + 1 >= m_run.vStage.size())
			return false;
		StartStage(m_nStage + 1);
		return true;
	}

	void ReplayState::Update() {
		if (m_screen != Screen::Playing || !m_pGame)
			return;

		const uint64_t tCur = GetTickCount64();
		const uint64_t dt = std::min<uint64_t>(tCur - m_tLast, 250);
		m_tLast = tCur;
		if (m_bPaused)
			return;
		m_nFrameAcc += dt * TPS * m_nSpeed;
		while (m_nFrameAcc >= 1000) {
			m_nFrameAcc -= 1000;
			if (!StepFrame()) {
				m_screen = Screen::Done;
				Sound::StopAll();
				return;
			}
		}
	}

	void ReplayState::OnKeyDown(const WPARAM wParam, const bool bRepeat) {
		switch (m_screen) {
		case Screen::List: {
			const int nCount = static_cast<int>(m_vFile.size()) + 1; // 0 = BACK
			switch (wParam) {
			case VK_UP:
				m_nCursor = (m_nCursor + nCount - 1) % nCount;
				break;
			case VK_DOWN:
				m_nCursor = (m_nCursor + 1) % nCount;
				break;
			case VK_RETURN:
			case VK_SPACE:
				if (bRepeat)
					break;
				if (m_nCursor == 0)
					ChangeState(TitleState::GetInstance());
				else
					StartReplay(m_vFile[m_nCursor - 1]);
				break;
			case VK_ESCAPE:
				if (!bRepeat)
					ChangeState(TitleState::GetInstance());
				break;
			default:
				break;
			}
			break;
		}
		case Screen::Playing:
			switch (wParam) {
			case VK_F7:
				if (!bRepeat) {
					m_nSpeed = (m_nSpeed >= 8) ? 1 : m_nSpeed * 2;
					Sound::SetEnabled(m_nSpeed == 1);
				}
				break;
			case VK_SPACE:
				if (!bRepeat) {
					m_bPaused = !m_bPaused;
					Sound::SetPaused(m_bPaused);
				}
				break;
			case VK_ESCAPE:
				if (!bRepeat) {
					m_pGame = nullptr;
					Sound::StopAll();
					m_screen = Screen::List;
				}
				break;
			default:
				break;
			}
			break;
		case Screen::Done:
			if (!bRepeat && (wParam == VK_RETURN || wParam == VK_ESCAPE || wParam == VK_SPACE)) {
				m_pGame = nullptr;
				m_screen = Screen::List;
			}
			break;
		}
	}

	void ReplayState::Draw() {
		if (m_screen == Screen::List) {
			std::vector<tstring> vItem = { _T("BACK") };
			const int nFirst = std::clamp(m_nCursor - MAX_VISIBLE / 2, 0, std::max(0, static_cast<int>(m_vFile.size()) - MAX_VISIBLE));
			for (int i = nFirst; i < std::min(static_cast<int>(m_vFile.size()), nFirst + MAX_VISIBLE); ++i)
				vItem.push_back(m_vFile[i].stem().native());
			int nShownCursor = 0;
			if (m_nCursor > 0)
				nShownCursor = m_nCursor - nFirst;
			std::vector<tstring> vInfo;
			if (m_vFile.empty())
				vInfo.push_back(_T("NO REPLAY YET"));
			if (!m_sError.empty())
				vInfo.push_back(m_sError);
			UI::MenuBox(_T("REPLAY"), vItem, nShownCursor, false, vInfo);
			return;
		}
		if (!m_pGame)
			return;

		if (m_nIntroLeft > 0) {
			m_pGame->Draw({ 0, 0 });
			Render::FillRect({ 0, 0, VIEW_W, VIEW_H }, COLOR_BG);
			TCHAR sz[32];
			_stprintf_s(sz, 32, _T("STAGE %02d"), m_run.vStage[m_nStage].nStageIdx);
			Sprites::DrawMsxText(12 * TILE_SIZE, 9 * TILE_SIZE, sz);
		}
		else {
			m_pGame->Draw({ 0, 0 });
		}

		TCHAR sz[64];
		_stprintf_s(sz, 64, _T("REPLAY x%d%s"), m_nSpeed, m_bPaused ? _T(" PAUSE") : _T(""));
		Render::Text(4, 4, sz, COLOR_TEXT_HI, Render::FontSize::Tiny);
		if (m_nDesync > 0)
			Render::Text(VIEW_W - 4, 4, _T("DESYNC"), COLOR_TEXT_WARN, Render::FontSize::Tiny, Render::Align::Right);

		if (m_screen == Screen::Done) {
			_stprintf_s(sz, 64, _T("%d STAGES  %s"), static_cast<int>(m_vResult.size()), m_nDesync ? _T("DESYNC") : _T("ALL MATCH"));
			UI::MenuBox(_T("REPLAY END"), { _T("OK") }, 0, true, { sz });
		}
	}

}
