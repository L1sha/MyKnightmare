#include "stdafx.h"
#include "Crystal.h"
#include "Weapon.h"
#include "Sprites.h"
#include "GameTables.h"

namespace {

	constexpr int CRYSTAL_CYCLE = 7;
	constexpr int FALL_PER_MOVE = 159 * Pixel::SUB / 256;

	constexpr const char* BALL[CRYSTAL_CYCLE] = { "black", "black", "black", "lightblue", "cyan", "white", "darkred" };
	constexpr const char* ICON_COLOR[4] = { "white", "black", "white", "darkblue" };

}

Crystal::Crystal(const CrystalKind kind, const int nPlayerX) : m_kind(kind) {
	m_nCenterX = std::clamp(nPlayerX, 40, 208);
	m_nY = Pixel::FromPixel(-32); // 224
}

PowerColor Crystal::GetColor() const {
	static constexpr PowerColor COLOR[CRYSTAL_CYCLE] = {
		PowerColor::Black, PowerColor::Black, PowerColor::Black, PowerColor::Blue, PowerColor::LightBlue, PowerColor::White, PowerColor::Red,
	};
	return COLOR[m_nIndex % CRYSTAL_CYCLE];
}

WeaponType Crystal::GetWeapon() const {
	return Weapon::GetItemWeapon(m_nIndex);
}

int Crystal::GetScreenX() const {
	const int k = m_nAngle & 0xFF;
	int nFold = k;
	bool bNeg = false;
	if (k < 65) {
		nFold = k;
	}
	else if (k < 128) {
		nFold = 128 - k;
		bNeg = true;
	}
	else if (k < 192) {
		nFold = k - 128;
		bNeg = true;
	}
	else {
		nFold = 256 - k;
	}
	const int nCos = Table::COS255[nFold] * 32 / 256;
	return m_nCenterX + (bNeg ? -nCos : nCos);
}

bool Crystal::Hit() {
	if (m_bHitPending)
		return false;
	m_bHitPending = true;
	return true;
}

void Crystal::Advance() {
	if (m_kind == CrystalKind::Power) {
		m_nIndex = (m_nIndex + 1) % CRYSTAL_CYCLE;
		if (m_nIndex >= SwayFrom)
			m_nAngleStep = 1;
	}
	else {
		m_nIndex = (m_nIndex + 1) % Weapon::ITEM_CYCLE;
		m_nAngleStep = (m_nIndex >= SwayFrom) ? 1 : 0;
	}
}

void Crystal::Update() {
	if (m_bHitPending) {
		Advance();
		m_bHitPending = false;
	}
	m_nY += FALL_PER_MOVE;
	m_nAngle = (m_nAngle + m_nAngleStep) & 0xFF;

	if (GetScreenY() >= 168)
		m_bDead = true;
}

void Crystal::Draw(const Render::Point origin, const uint64_t tickCur, const WeaponType held) const {
	const char* szIcon = ICON_COLOR[(tickCur >> 2) & 3];
	std::string sName;
	if (m_kind == CrystalKind::Power) {
		sName = std::string(Spr::CrystalPrefix) + BALL[m_nIndex % CRYSTAL_CYCLE] + "_" + szIcon;
	}
	else {
		const WeaponType weapon = GetWeapon();
		sName = std::string("weapon_item_") + Weapon::GetItemName(weapon, weapon != WeaponType::None && weapon == held) + "_" + szIcon;
	}
	Sprites::Draw(sName, origin.x + GetScreenX(), origin.y + GetScreenY());
}
