#pragma once

#include "Pixel.h"

class Stage;

// 크리스탈로 얻는 강화 상태
struct PlayerPower {
	WeaponType weapon = WeaponType::Arrow;
	int nWeaponLv = 1;
	int nSpeedLv = 0;
	int nShieldHP = -1;
	int nTransparentTicks = 0;
	int nCrushTicks = 0;
};

struct PadState {
	bool bLeft = false;
	bool bRight = false;
	bool bUp = false;
	bool bDown = false;
	bool bFire = false;
	bool bFirePressed = false;
};

class Player {
public:
	static constexpr int BODY_W = 10;
	static constexpr int BODY_H = 10;

	void Spawn(const Stage& stage, const PlayerPower& power);
	void Warp(const int nDir);
	void Update(const Stage& stage, const PadState& pad);
	void Draw(const Render::Point origin, const int nCamY, const uint64_t tickCur) const;

	void Kill();
	bool UpdateWalkOff(const Stage& stage, const uint64_t tickCur);
	bool ConsumeFire();
	void OnFireBlocked() { m_nSinceTrigger = AUTO_FIRE_TICKS; }
	void SetGodMode(const bool bGod) { m_bGodMode = bGod; }

	bool IsAlive() const { return m_state == LifeState::Alive; }
	bool IsDead() const { return m_state == LifeState::Dead; }
	bool IsGodMode() const { return m_bGodMode; } // 디버그 무적
	bool IsTransparent() const { return m_power.nTransparentTicks > 0; }
	bool IsCrushing() const { return m_power.nCrushTicks > 0; }

	int GetLeftPx() const { return Pixel::ToPixel(m_nX) - 8; }
	int GetTopPx() const { return Pixel::ToPixel(m_nY) - 8; }
	int GetX() const { return m_nX; }
	int GetY() const { return m_nY; }
	Render::Rect GetBodyRect() const;

	PlayerPower& GetPower() { return m_power; }
	const PlayerPower& GetPower() const { return m_power; }

private:
	enum class LifeState {
		Alive,
		Dying,
		Dead,
	};

	// Probe (탐침) 8개
	enum Probe { TopL, TopR, MidL, MidR, BotL, BotR, AboveL, AboveR, ProbeCount };
	void ReadProbes(const Stage& stage, const int nTopLeftX, const int nTopLeftY, bool abBlock[ProbeCount]) const;

	LifeState m_state = LifeState::Dead;
	int m_nX = 0;
	int m_nY = 0;
	PlayerPower m_power;

	int m_nDyingTicks = 0;
	int m_nDraw = -1;          // 공격: -1 = 공격 가능, 0~5 = 활시위 당기는 중
	int m_nSinceTrigger = 0;   // 마지막으로 당긴 뒤 프레임 (연사 간격)
	bool m_bFireRequest = false;
	bool m_bGodMode = false;

	int m_nWalk = 0;         // 걷는 그림 번갈아가며 그리기
	int m_nAnimFrame = 0;
	enum WalkStep {
		WalkSetup = 0,
		WalkGlide = 1,
		WalkExit = 2,
	};
	int m_nWalkStep = WalkSetup;
	int m_nWalkY = 0;
	int m_nWalkX = 0;
	int m_nWalkVY = 0;
	int m_nWalkVX = 0;
	bool m_bWalkFlat = false;
};
