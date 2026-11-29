#pragma once

class Stage;

namespace Weapon {

	enum Value {
		ArrowLv1 = 0,
		ArrowLv2,
		TwinArrowLv1,
		TwinArrowLv2,
		SwordLv1,
		SwordLv2,
		BoomerangLv1,
		BoomerangLv2,
		FireLv1,
		FireLv2,
		FireArrowLv1,
		FireArrowLv2,
	};

}

class PlayerShot {
public:
	PlayerShot(const int nValue, const int nX, const int nY, const int nVX256, const int nVY256);

	void Update(const Stage& stage, const int nPlayerLeft, const int nPlayerTop); // 구간 시계 짝수 프레임마다
	void Draw(const Render::Point origin, const int nCamY, const uint64_t tickCur) const;

	int GetValue() const { return m_nValue; }
	int GetSlot() const { return m_nSlot; }
	void SetSlot(const int nSlot) { m_nSlot = nSlot; }
	Render::Rect GetHitbox() const;
	bool IsPierce() const;

	bool IsDead() const { return m_bDead; }
	void Kill() { m_bDead = true; }


private:
	bool IsBoomerang() const { return m_nValue == Weapon::BoomerangLv1 || m_nValue == Weapon::BoomerangLv2; }

	int m_nValue = 0;
	int m_nSlot = 0;
	int m_nX = 0;
	int m_nY = 0;
	int m_nVX = 0;
	int m_nVY = 0;
	int m_nMoves = 0;
	int m_nRamp = 0;
	bool m_bReturning = false;
	bool m_bDead = false;
};
