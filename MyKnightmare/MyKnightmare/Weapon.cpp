#include "stdafx.h"
#include "Weapon.h"

namespace Weapon {

	namespace {

		constexpr int PX = Pixel::SUB;

		constexpr Spec SPEC[12] = {
			{ Spr::ShotArrow, 2, 6, -8 * PX, 4, 8, false, 1 },
			{ Spr::ShotArrow, 2, 6, -8 * PX, 4, 8, false, 1 },
			{ Spr::ShotDoubleArrow, 2, 2, -152, 13, 8, false, 1 },
			{ Spr::ShotDoubleArrow, 3, 2, -8 * PX, 13, 8, false, 1 },
			{ Spr::ShotSword, 3, 5, -9 * PX, 4, 8, false, 1 },
			{ Spr::ShotDoubleSword, 3, 2, -8 * PX, 13, 8, false, 1 },
			{ Spr::ShotBoomerang, 2, 3, 0, 10, 8, true, 2 },
			{ Spr::ShotBoomerang, 3, 3, 0, 10, 8, true, 2 },
			{ Spr::ShotFire, 1, 6, -8 * PX, 5, 5, true, 2 },
			{ Spr::ShotFire, 1, 6, -8 * PX, 5, 5, true, 2 },
			{ Spr::ShotFireArrow, 2, 4, -8 * PX, 5, 8, true, 2 },
			{ Spr::ShotFireArrow, 3, 4, -8 * PX, 5, 8, true, 2 },
		};

		int BaseValueOf(const WeaponType type) {
			switch (type) {
			case WeaponType::TwinArrow:
				return TwinArrowLv1;
			case WeaponType::Sword:
				return SwordLv1;
			case WeaponType::Boomerang:
				return BoomerangLv1;
			case WeaponType::Fire:
				return FireLv1;
			case WeaponType::FireArrow:
				return FireArrowLv1;
			default:
				return ArrowLv1;
			}
		}

	}

	int ValueOf(const WeaponType type, const int nLv) {
		return BaseValueOf(type) + ((nLv >= 2) ? 1 : 0);
	}

	const Spec& GetSpec(const int nValue) {
		return SPEC[std::clamp(nValue, 0, 11)];
	}

	bool Fire(const WeaponType type, const int nLv, const int nPlayerLeft, const int nPlayerTop, std::vector<PlayerShot>& vShot) {
		// 화면 상에 최대 2개의 탄환만 존재 가능
		const int nValue = ValueOf(type, nLv);
		const Spec& spec = GetSpec(nValue);
		const int x = Pixel::FromPixel(nPlayerLeft + spec.nXAdjust);
		const int y = Pixel::FromPixel(nPlayerTop - 8);
		bool abUsed[3] = {};
		for (const PlayerShot& shot : vShot) {
			if (!shot.IsDead() && shot.GetSlot() >= 0 && shot.GetSlot() < 3)
				abUsed[shot.GetSlot()] = true;
		}

		if (nValue == FireLv1 || nValue == FireLv2) {
			// ShotFire는 3개 발사된다. 예외 처리
			if (abUsed[0] || (abUsed[1] && abUsed[2]))
				return false;
			vShot.erase(std::remove_if(vShot.begin(), vShot.end(), [](const PlayerShot& shot) { return shot.GetSlot() == 1 || shot.GetSlot() == 2; }), vShot.end());
			if (nValue == FireLv1) {
				// 부채꼴로 3개
				vShot.emplace_back(nValue, x, y, 0, spec.nDY * 16);
				vShot.emplace_back(nValue, x, y, -768, -1881);
				vShot.emplace_back(nValue, x, y, 768, -1881);
			}
			else {
				// 평행하게 3개
				vShot.emplace_back(nValue, x, y, 0, spec.nDY * 16);
				vShot.emplace_back(nValue, x - 16 * PX, y + 16 * PX, 0, spec.nDY * 16);
				vShot.emplace_back(nValue, x + 16 * PX, y + 16 * PX, 0, spec.nDY * 16);
			}
			const size_t n = vShot.size();
			for (int i = 0; i < 3; ++i)
				vShot[n - 3 + i].SetSlot(i);
			return true;
		}

		for (int nSlot = 0; nSlot < spec.nMaxShots && nSlot < 3; ++nSlot) {
			if (abUsed[nSlot])
				continue;
			vShot.emplace_back(nValue, x, y, 0, spec.nDY * 16); // -2432 / -2304 / -2048
			vShot.back().SetSlot(nSlot);
			return true;
		}
		return false;
	}

	WeaponType GetItemWeapon(const int nIndex) {
		static constexpr WeaponType CYCLE[ITEM_CYCLE] = {
			WeaponType::None, WeaponType::None, WeaponType::None, WeaponType::TwinArrow,
			WeaponType::Fire, WeaponType::Boomerang, WeaponType::Sword, WeaponType::FireArrow,
		};
		return CYCLE[((nIndex % ITEM_CYCLE) + ITEM_CYCLE) % ITEM_CYCLE];
	}

	const char* GetItemName(const WeaponType type, const bool bLv2) {
		switch (type) {
		case WeaponType::TwinArrow:
			return "double_arrow";
		case WeaponType::Fire:
			return "fire";
		case WeaponType::Boomerang:
			return "boomerang";
		case WeaponType::Sword:
			return bLv2 ? "double_sword" : "sword";
		case WeaponType::FireArrow:
			return "fire_arrow";
		default:
			return "none";
		}
	}

}
