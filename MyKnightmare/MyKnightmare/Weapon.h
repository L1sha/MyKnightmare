#pragma once

#include "PlayerShot.h"

namespace Weapon {

	struct Spec {
		const char* szSprite;
		int nMaxShots;
		int nXAdjust;
		int nDY;
		int nBoxH;
		int nBoxW;
		bool bPierce;
		int nBossDamage;
	};

	int ValueOf(const WeaponType type, const int nLv);
	const Spec& GetSpec(const int nValue);

	// 발사할 수 있으면 탄을 넣고 true
	bool Fire(const WeaponType type, const int nLv, const int nPlayerLeft, const int nPlayerTop, std::vector<PlayerShot>& vShot);

	constexpr int ITEM_CYCLE = 8;
	WeaponType GetItemWeapon(const int nIndex);
	const char* GetItemName(const WeaponType type, const bool bLv2);

}
