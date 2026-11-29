#include "stdafx.h"
#include "Ending.h"
#include "KnightmareGame.h"
#include "Sprites.h"
#include "Sound.h"
#include "Paths.h"

namespace {

	constexpr int X = 120;
	constexpr int CAPTION_FRAMES = 180;
	constexpr int MEET_WAIT = 120;
	constexpr int LAST_WAIT = 256;

	int PrincessTexture() {
		static int s_tex = 0;
		if (s_tex == 0)
			s_tex = Render::LoadTexture((Path::GetAssetDir() / Asset::EndingPrincess).c_str());
		return s_tex;
	}

}

void Ending::Start(const int nWaitFrames) {
	*this = Ending{};
	m_nWait = std::max(0, nWaitFrames);
}

bool Ending::Update() {
	++m_nFrame;
	switch (m_nPhase) {
	case WaitSound:
		if (--m_nWait > 0)
			return false;
		Sound::PlayBgm(Sound::Music::Ending, false);
		m_nWait = CAPTION_FRAMES;
		m_nPhase = Caption;
		return false;
	case Caption:
		if (--m_nWait > 0)
			return false;
		m_nPrincessY = 0;
		m_nPlayerY = 151 << 8;
		m_nPhase = PrincessDescends;
		return false;
	case PrincessDescends:
		m_nPrincessY += 112;
		if ((m_nPrincessY >> 8) >= 72)
			m_nPhase = PlayerAscends;
		return false;
	case PlayerAscends:
		m_nPlayerY -= 160;
		if ((m_nPlayerY >> 8) < 91) {
			m_nWait = MEET_WAIT;
			m_nPhase = Meet;
		}
		return false;
	case Meet:
		if (--m_nWait > 0)
			return false;
		m_nClock = 13;
		m_nPhase = Shrink;
		return false;
	case Shrink:
		if (m_nFrame & 1)
			return false;
		if (--m_nClock < 0) {
			m_nWait = LAST_WAIT;
			m_nPhase = Farewell;
			return false;
		}
		if (m_nWidth >= m_nHeight) {
			const bool bEqual = (m_nWidth == m_nHeight);
			++m_nLeft;
			m_nWidth -= 2;
			if (!bEqual)
				return false;
		}
		++m_nTop;
		m_nHeight -= 2;
		return false;
	default:
		return --m_nWait <= 0;
	}
}

void Ending::Draw(const KnightmareGame& game) const {
	const Render::Point origin = { 0, 0 };
	if (m_nPhase <= Caption) {
		game.GetStage().Draw(origin, m_nFrame);
		if (m_nPhase == Caption) {
			Render::FillRect({ 0, 0, VIEW_W, VIEW_H }, COLOR_BG);
			Sprites::DrawMsxText(2 * TILE_SIZE, 13 * TILE_SIZE, _T("YOU HAVE BEATEN ALL DEMONS !"));
		}
		game.DrawHud(origin, MAX_STAGE + 1, 1);
		return;
	}

	game.GetStage().Draw(origin, m_nFrame);
	// 지워진 가장자리 (이름 표 0 = 검정). 스프라이트는 그 위에 그대로 남는다
	if (m_nPhase >= Shrink) {
		const int l = m_nLeft * TILE_SIZE, t = m_nTop * TILE_SIZE, w = m_nWidth * TILE_SIZE, h = m_nHeight * TILE_SIZE;
		Render::FillRect({ 0, 0, VIEW_W, t }, COLOR_BG);
		Render::FillRect({ 0, t + h, VIEW_W, VIEW_H - (t + h) }, COLOR_BG);
		Render::FillRect({ 0, t, l, h }, COLOR_BG);
		Render::FillRect({ l + w, t, VIEW_W - (l + w), h }, COLOR_BG);
	}
	Render::Sprite(PrincessTexture(), { X, (m_nPrincessY >> 8) - 8, 20, 33 }, { 0, 0, 20, 33 });
	const bool bWalking = (m_nPhase == PlayerAscends);
	Sprites::Draw(std::string(Spr::PlayerWalkPrefix) + ((bWalking && (m_nFrame & 8)) ? "1" : "0"), X, m_nPlayerY >> 8);
	if (m_nPhase == Farewell)
		Sprites::DrawMsxText(7 * TILE_SIZE, 15 * TILE_SIZE, _T("LOVE IS FOREVER..."));
	game.DrawHud(origin, MAX_STAGE + 1, 1);
}
