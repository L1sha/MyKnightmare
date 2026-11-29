#include "stdafx.h"
#include "PlayerShot.h"
#include "Weapon.h"
#include "Stage.h"
#include "Sprites.h"

namespace {

	constexpr int BOOMERANG_RAMP[] = { 12, 12, 11, 11, 10, 10, 9, 9, 9, 9, 8, 8, 8, 7, 7, 6, 6, 5, 4, 3, 2, 1 };
	constexpr int RAMP_LEN = static_cast<int>(std::size(BOOMERANG_RAMP));

}

PlayerShot::PlayerShot(const int nValue, const int nX, const int nY, const int nVX256, const int nVY256)
	: m_nValue(nValue), m_nX(nX * (256 / Pixel::SUB)), m_nY(nY * (256 / Pixel::SUB)), m_nVX(nVX256), m_nVY(nVY256) {
}

Render::Rect PlayerShot::GetHitbox() const {
	const Weapon::Spec& spec = Weapon::GetSpec(m_nValue);
	return { Pixel::FromPixel(m_nX >> 8), Pixel::FromPixel(m_nY >> 8), Pixel::FromPixel(spec.nBoxW), Pixel::FromPixel(spec.nBoxH) };
}

bool PlayerShot::IsPierce() const {
	return Weapon::GetSpec(m_nValue).bPierce;
}

void PlayerShot::Update(const Stage& stage, const int nPlayerLeft, const int nPlayerTop) {
	// 화면 고정: 배경이 한 칸 올라가면 탄도 그만큼 같이 올라간다
	m_nY -= stage.GetScrollDelta() * (256 / Pixel::SUB);
	const int nCamTop = stage.GetCamTopPx();
	++m_nMoves;

	// 부메랑 별도 처리
	if (IsBoomerang()) {
		m_nX = nPlayerLeft << 8;
		int nStep = 0;
		if (!m_bReturning) {
			nStep = -BOOMERANG_RAMP[m_nRamp] * 128;
			if (++m_nRamp >= RAMP_LEN) {
				m_bReturning = true;
				m_nRamp = RAMP_LEN - 1;
			}
		}
		else if (m_nRamp >= 0) {
			nStep = BOOMERANG_RAMP[m_nRamp--] * 128;
		}
		else {
			nStep = 6 << 8;
		}
		m_nY += nStep;
		if (((nPlayerTop + 8 - (m_nY >> 8)) & 0xFF) < 10)
			m_bDead = true;
		return;
	}

	const bool bFireSide = (m_nValue == Weapon::FireLv1 && m_nSlot != 0);
	m_nX += m_nVX;
	m_nY += m_nVY;
	const int nScreenY = ((m_nY >> 8) - nCamTop) & 0xFF;
	if (bFireSide) {
		// x축 움직임이 있는 탄환 별도 처리
		if (((nScreenY + 9) & 0xFF) < 9 || ((((m_nX >> 8) & 0xFF) - 229) & 0xFF) < 10)
			m_bDead = true;
		return;
	}
	// y축 위치에 따라 화면 위로 나감 처리
	if (((nScreenY - 229) & 0xFF) < 10)
		m_bDead = true;
}

void PlayerShot::Draw(const Render::Point origin, const int nCamY, const uint64_t tickCur) const {
	(void)tickCur;
	const Weapon::Spec& spec = Weapon::GetSpec(m_nValue);
	std::string sName = spec.szSprite;
	if (IsBoomerang())
		sName += "_" + std::to_string((m_nMoves >> 2) & 3);
	Sprites::Draw(sName, origin.x + (m_nX >> 8), origin.y + (m_nY >> 8) - Pixel::ToPixel(nCamY));
}
