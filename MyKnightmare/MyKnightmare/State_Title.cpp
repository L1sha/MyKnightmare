#include "stdafx.h"
#include "State_Title.h"
#include "State_Game.h"
#include "State_Replay.h"
#include "Record.h"
#include "Sprites.h"
#include "Paths.h"
#include "App.h"
#include "UI.h"

namespace State {

	void TitleState::OnEnter(void*) {
		m_nCursor = 0;
#ifdef _DEBUG
		m_bStagePopup = false;
#endif
		m_bConfirmReset = false;
	}

	void TitleState::OnKeyDown(const WPARAM wParam, const bool bRepeat) {
		if (m_bConfirmReset) {
			switch (wParam) {
			case VK_UP:
			case VK_DOWN:
				m_nConfirmCursor ^= 1;
				break;
			case VK_RETURN:
			case VK_SPACE:
				if (bRepeat)
					break;
				if (m_nConfirmCursor == 1) {
					Record::Reset();
				}
				m_bConfirmReset = false;
				break;
			case VK_ESCAPE:
				if (!bRepeat)
					m_bConfirmReset = false;
				break;
			default:
				break;
			}
			return;
		}

#ifdef _DEBUG
		if (m_bStagePopup) {
			const int nStageCount = m_stageSet.GetCount();
			switch (wParam) {
			case VK_UP:
				m_nStageCursor = (m_nStageCursor + nStageCount - 1) % nStageCount;
				break;
			case VK_DOWN:
				m_nStageCursor = (m_nStageCursor + 1) % nStageCount;
				break;
			case VK_RETURN:
			case VK_SPACE:
				if (!bRepeat) {
					int nStage = m_nStageCursor + 1;
					ChangeState(GameState::GetInstance(), &nStage);
				}
				break;
			case VK_ESCAPE:
				if (!bRepeat)
					m_bStagePopup = false;
				break;
			default:
				break;
			}
			return;
		}
#endif

		const int nCount = static_cast<int>(TitleSelectIdx::Count);
		switch (wParam) {
		case VK_UP:
			m_nCursor = (m_nCursor + nCount - 1) % nCount;
			break;
		case VK_DOWN:
			m_nCursor = (m_nCursor + 1) % nCount;
			break;
		case VK_RETURN: // 엔터키
		case VK_SPACE:
			if (bRepeat)
				break;
			switch (static_cast<TitleSelectIdx>(m_nCursor)) {
			case TitleSelectIdx::Start: {
				int nStage = 1;
				ChangeState(GameState::GetInstance(), &nStage);
				break;
			}
#ifdef _DEBUG
			case TitleSelectIdx::StageSelect:
				m_stageSet = StageSet{};
				if (m_stageSet.LoadFromDir(Path::GetMapDefaultDir(), _T("Stage")) && m_stageSet.GetCount() > 0) {
					m_bStagePopup = true;
					m_nStageCursor = std::min(m_nStageCursor, m_stageSet.GetCount() - 1);
				}
				break;
#endif
			case TitleSelectIdx::Replay:
				ChangeState(ReplayState::GetInstance());
				break;
			case TitleSelectIdx::ResetRecord:
				m_bConfirmReset = true;
				m_nConfirmCursor = 0;
				break;
			case TitleSelectIdx::Exit:
				PostQuitMessage(0);
				break;
			default:
				break;
			}
			break;
		case VK_ESCAPE:
			if (!bRepeat)
				PostQuitMessage(0);
			break;
		default:
			break;
		}
	}

	void TitleState::Draw() {
		const Render::Rect rc = Render::LogicalRect();
		const int tex = Sprites::GetTexture();

		// 타이틀 로고
		static int s_texLogo = 0;
		if (s_texLogo == 0)
			s_texLogo = Render::LoadTexture((Path::GetAssetDir() / Asset::TitleLogo).c_str());
		Render::Sprite(s_texLogo, { (rc.w - 128) / 2, 8, 128, 56 }, { 0, 0, 128, 56 });
		Sprites::DrawMsxText((rc.w - 12 * 8) / 2, 68, _T("\x00A9KONAMI 1986"));
		(void)tex;

#ifdef _DEBUG
		// 디버그 전용 스테이지 선택
		UI::MenuBox(_T("MENU"), { _T("GAME START"), _T("STAGE SELECT"), _T("REPLAY"), _T("RESET RECORD"), _T("EXIT") }, m_nCursor, false);
#else
		UI::MenuBox(_T("MENU"), { _T("GAME START"), _T("REPLAY"), _T("RESET RECORD"), _T("EXIT") }, m_nCursor, false);
#endif

		TCHAR sHi[32];
		_stprintf_s(sHi, 32, _T("HI SCORE %07d"), Record::GetHiScore());
		Render::Text(rc.w / 2, 150, sHi, COLOR_TEXT, Render::FontSize::Tiny, Render::Align::Center);
		Render::Text(rc.w / 2, 164, _T("ARROWS MOVE  Z/SPACE FIRE  ESC PAUSE"), COLOR_TEXT_DIM, Render::FontSize::Tiny, Render::Align::Center);

		if (m_bConfirmReset)
			UI::MenuBox(_T("RESET RECORD"), { _T("NO"), _T("YES") }, m_nConfirmCursor, true, { _T("HI SCORE AND REACHED STAGE") });

#ifdef _DEBUG
		if (m_bStagePopup) {
			std::vector<tstring> vItem;
			for (int nStage = 1; nStage <= m_stageSet.GetCount(); ++nStage) {
				TCHAR sz[16];
				_stprintf_s(sz, 16, _T("STAGE %d"), nStage);
				vItem.push_back(sz);
			}
			UI::MenuBox(_T("STAGE SELECT"), vItem, m_nStageCursor, true);
		}
#endif
	}

}
