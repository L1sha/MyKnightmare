#pragma once

class Stage;

// 웨폰 아이템: 쏠 때마다 무지 x3 -> 더블 애로우 -> 파이어 -> 부메랑 -> 소드 -> 파이어 애로우 -> 처음
// 파워 크리스탈: 흑 x3 -> 청(속도) -> 수청(실드) -> 백(투명) -> 적(박치기) -> 처음
class Crystal {
public:
	Crystal(const CrystalKind kind, const int nPlayerX);

	void Update();
	void Draw(const Render::Point origin, const uint64_t tickCur, const WeaponType held) const;
	bool Hit();
	bool CanBeHit() const { return !m_bHitPending; }

	CrystalKind GetKind() const { return m_kind; }
	PowerColor GetColor() const;
	WeaponType GetWeapon() const;
	bool IsEmpty() const { return m_nIndex < EmptyCount; } // 무지/흑: 1000점

	int GetScreenX() const;
	int GetScreenY() const { return Pixel::ToPixel(m_nY); }
	Render::Rect GetScreenRect() const { return { GetScreenX(), GetScreenY(), 16, 16 }; }

	bool IsDead() const { return m_bDead; }
	void Kill() { m_bDead = true; }

private:
	CrystalKind m_kind;
	enum : int {
		EmptyCount = 3,
		SwayFrom = 4,
	};

	int m_nIndex = 0;
	int m_nCenterX = 0;
	int m_nY = 0;
	int m_nAngle = 64;
	int m_nAngleStep = 0;
	bool m_bDead = false;
	bool m_bHitPending = false;
	void Advance();
};
