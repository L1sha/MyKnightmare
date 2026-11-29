#include "stdafx.h"
#include "Player.h"
#include "Stage.h"
#include "Sprites.h"
#include "Geometry.h"
#include "GameMath.h"
#include "Sound.h"

namespace {

	constexpr int PROBE[8][2] = { { 1, 4 }, { 1, 11 }, { 8, 2 }, { 8, 13 }, { 14, 4 }, { 14, 11 }, { -7, 4 }, { -7, 11 } };

}

void Player::Spawn(const Stage& stage, const PlayerPower& power) {
	m_state = LifeState::Alive;
	m_nX = Pixel::FromPixel(PLAYER_START_X + 8);
	m_nY = stage.GetCamY() + Pixel::FromPixel(PLAYER_START_Y + 8);
	m_power = power;
	m_nDyingTicks = 0;
	m_nDraw = -1;
	m_nSinceTrigger = AUTO_FIRE_TICKS;
	m_bFireRequest = false;
	m_nWalk = 0;
	m_nAnimFrame = 0;
	m_nWalkStep = WalkSetup;
}

void Player::Warp(const int nDir) {
	(void)nDir;
	const int nLeft = (-GetLeftPx() - 16) & 0xFF;
	m_nX = Pixel::FromPixel(nLeft + 8);
}

void Player::ReadProbes(const Stage& stage, const int nTopLeftX, const int nTopLeftY, bool abBlock[ProbeCount]) const {
	for (int nIdx = 0; nIdx < ProbeCount; ++nIdx)
		abBlock[nIdx] = stage.IsBlockedPx(nTopLeftX + PROBE[nIdx][1], nTopLeftY + PROBE[nIdx][0]);
}

Render::Rect Player::GetBodyRect() const {
	return Geometry::CenterRect(m_nX, m_nY, BODY_W, BODY_H); // 10x10
}

bool Player::UpdateWalkOff(const Stage& stage, const uint64_t tickCur) {
	// 보스 격파 연출

	if (m_state != LifeState::Alive)
		return false;
	if ((tickCur & 7) == 0)
		m_nAnimFrame ^= 1;

	const int nCamTop = stage.GetCamTopPx();
	if (m_nWalkStep == WalkSetup) {
		m_nWalkY = (GetTopPx() - nCamTop) << 8;
		m_nWalkX = GetLeftPx() << 8;
		const double dy = static_cast<double>((m_nWalkY >> 8) - 32);
		const double dx = static_cast<double>(120 - (m_nWalkX >> 8));
		const int nAngle = static_cast<int>(std::lround(std::atan2(dy, dx) * 128.0 / 3.14159265358979)) & 0xFF;
		int nVY = 0, nVX = 0, nVY128 = 0;
		GameMath::SinCos(nAngle, nVY, nVX, nVY128);
		m_bWalkFlat = ((nAngle & 0x7F) < 5 || (nAngle & 0x7F) >= 123);
		m_nWalkVY = m_bWalkFlat ? 0 : nVY;
		m_nWalkVX = nVX;
		m_nWalkStep = WalkGlide;
		return false;
	}

	m_nWalkY += m_nWalkVY;
	m_nWalkX += m_nWalkVX;
	m_nY = Pixel::FromPixel((m_nWalkY >> 8) + nCamTop + 8) + ((m_nWalkY & 0xFF) * Pixel::SUB >> 8);
	m_nX = Pixel::FromPixel((m_nWalkX >> 8) + 8) + ((m_nWalkX & 0xFF) * Pixel::SUB >> 8);
	if (m_nWalkStep == WalkGlide) {
		// 1단계: 행 32 위로 올라가거나, 수평이면 열 120에 닿을 때까지
		if ((m_nWalkY >> 8) < 32 || (m_bWalkFlat && (m_nWalkX >> 8) == 120)) {
			m_nWalkStep = WalkExit;
			m_nWalkVX = 0;
			m_nWalkVY = -176;
		}
		return false;
	}
	// 2단계: 176/256 px씩 위로, 행 5 위로 나가면 끝
	return (m_nWalkY >> 8) < 5 || (m_nWalkY >> 8) >= 240;
}

void Player::Kill() {
	if (m_state != LifeState::Alive || m_bGodMode)
		return;
	m_state = LifeState::Dying;
	m_nDyingTicks = 0;
	m_bFireRequest = false;
	m_nDraw = -1;
}

bool Player::ConsumeFire() {
	const bool bRequest = m_bFireRequest;
	m_bFireRequest = false;
	return bRequest;
}

void Player::Update(const Stage& stage, const PadState& pad) {
	if (m_state == LifeState::Dying) {
		if (++m_nDyingTicks >= DYING_TICKS)
			m_state = LifeState::Dead;
		return;
	}
	if (m_state != LifeState::Alive)
		return;

	// 백, 적 크리스탈
	for (int* pTicks : { &m_power.nTransparentTicks, &m_power.nCrushTicks }) {
		if (*pTicks <= 0)
			continue;
		if (--(*pTicks) % POWER_UNIT_TICKS != 0)
			continue;
		const int nUnitsBefore = *pTicks / POWER_UNIT_TICKS + 1;
		if (nUnitsBefore <= 11)
			Sound::PlayEffect(Sound::Se::PowerWarn);
		if (*pTicks == 0) {
			Sound::PlayEffect(Sound::Se::PowerEnd);
			if (m_power.nShieldHP == 0)
				m_power.nShieldHP = -1;
		}
	}

	// Probe (탐침) 체크 및 처리

	bool abBlock[ProbeCount];

	if (stage.GetScrollDelta() > 0) {
		ReadProbes(stage, GetLeftPx(), GetTopPx(), abBlock);
		if (!((abBlock[TopL] && abBlock[TopR]) || (abBlock[AboveL] && abBlock[AboveR])))
			m_nY -= stage.GetScrollDelta();
	}

	const int nSpeedIdx = IsCrushing() ? SPEED_LEVEL_COUNT - 1 : std::clamp(m_power.nSpeedLv, 0, SPEED_LEVEL_COUNT - 1);
	const int nSpeedX = PLAYER_SPEED_X[nSpeedIdx];
	const int nSpeedY = PLAYER_SPEED_Y[nSpeedIdx];
	const int nDirX = (pad.bRight ? 1 : 0) - (pad.bLeft ? 1 : 0);
	const int nDirY = (pad.bDown ? 1 : 0) - (pad.bUp ? 1 : 0);
	const int nCamTop = stage.GetCamTopPx();

	if (nDirX == 0 && nDirY == 0) {
		m_nX &= ~(Pixel::SUB - 1);
		m_nY &= ~(Pixel::SUB - 1);
	}
	const int nOldX = m_nX;
	const int nOldY = m_nY;
	if (nDirY != 0)
		m_nY = std::clamp(m_nY + nDirY * nSpeedY, Pixel::FromPixel(nCamTop + PLAYER_MIN_Y + 8), Pixel::FromPixel(nCamTop + PLAYER_MAX_Y + 8));
	if (nDirX != 0)
		m_nX = std::clamp(m_nX + nDirX * nSpeedX, Pixel::FromPixel(PLAYER_MIN_X + 8), Pixel::FromPixel(PLAYER_MAX_X + 8));
	if (nDirX != 0 || nDirY != 0) {
		ReadProbes(stage, GetLeftPx(), GetTopPx(), abBlock);
		if (nDirY != 0 && ((nDirY < 0) ? (abBlock[TopL] && abBlock[TopR]) : (abBlock[BotL] && abBlock[BotR])))
			m_nY = nOldY;
		if (nDirX != 0 && ((nDirX < 0) ? (abBlock[MidL] || (abBlock[TopL] && abBlock[BotL])) : (abBlock[MidR] || (abBlock[TopR] && abBlock[BotR]))))
			m_nX = nOldX;
	}

	// 스크롤 압사
	if (GetTopPx() - nCamTop >= PLAYER_CRUSH_Y) {
		m_nY = Pixel::FromPixel(nCamTop + PLAYER_CRUSH_Y - 1 + 8);
		Kill();
		return;
	}

	// 이동
	m_nWalk = (m_nWalk + ((nDirX != 0) ? nSpeedX * 16 : (nDirY != 0) ? nSpeedY * 16 : nSpeedY * 8)) & 0xFFFF;
	m_nAnimFrame = (m_nWalk >> 11) & 1;

	// 공격
	if (m_nSinceTrigger < AUTO_FIRE_TICKS)
		++m_nSinceTrigger;
	if (m_nDraw >= 0) {
		if (++m_nDraw == FIRE_RELEASE_TICK)
			m_bFireRequest = true;
		if (m_nDraw >= FIRE_DRAW_TICKS)
			m_nDraw = -1;
	}
	else if (!IsCrushing() && (pad.bFirePressed || (pad.bFire && m_nSinceTrigger >= AUTO_FIRE_TICKS))) {
		m_nDraw = 0;
		m_nSinceTrigger = 0;
	}
}

void Player::Draw(const Render::Point origin, const int nCamY, const uint64_t tickCur) const {
	if (m_state == LifeState::Dead)
		return;

	const int x = origin.x + GetLeftPx();
	const int y = origin.y + GetTopPx() - Pixel::ToPixel(nCamY);

	if (m_state == LifeState::Dying) {
		const int c = 144 - m_nDyingTicks;
		if (c >= 81) {
			const std::string sBase = std::string(Spr::PlayerWalkPrefix) + std::to_string(m_nAnimFrame);
			Sprites::Draw((c & 4) ? sBase + "_white" : sBase, x, y);
		}
		else if (c >= 41) {
			const int nFrame = (c >= 73) ? 0 : (c >= 65) ? 1 : (c >= 57) ? 2 : 3;
			Sprites::Draw(Spr::PlayerDeathPrefix + std::to_string(nFrame), x, y);
		}
		return;
	}

	std::string sName = Spr::PlayerWalkPrefix;
	if (IsTransparent())
		sName = Spr::PlayerAnim2Prefix;
	else if (m_power.nShieldHP >= 0 && !IsCrushing())
		sName = Spr::PlayerAnim1Prefix;

	Render::Color tint = COLOR_WHITE;
	if (IsCrushing())
		tint = ((tickCur / 4) % 2 == 0) ? Render::Color{ 255, 90, 80, 255 } : Render::Color{ 255, 160, 140, 255 };
	Sprites::Draw(sName + std::to_string(m_nAnimFrame), x, y, tint);
}
