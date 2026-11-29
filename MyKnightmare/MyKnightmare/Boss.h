#pragma once

#include "Waves.h"

class Boss {
public:
	explicit Boss(const int nStage);

	void Update(const Waves::Env& env, Waves& waves);
	void Draw(const Render::Point origin, const uint64_t tickCur) const;

	enum class ShotHit {
		None = -1,
		Deflected = 0,
		Damaged,
		Killed,
	};
	ShotHit HitByShot(const int nShotX, const int nShotY, const int nWeaponValue);
	bool TouchesPlayer(const Render::Rect& rcPlayer) const;

	bool IsFighting() const { return m_phase == Phase::Fight; }
	bool IsDying() const { return m_phase == Phase::Dying; }
	bool IsFinished() const { return m_phase == Phase::Finished; }
	bool IsChaser() const { return m_nStage == 1 || m_nStage == 5 || m_nStage == 6 || m_nStage == 8; }
	bool IsBorderFlash() const { return m_phase == Phase::Dying && m_nDeathTick < 64 && (m_nDeathTick & 2); }
	int GetX() const { return Px(m_nX); }
	int GetY() const { return Px(m_nY); }

private:
	enum class Phase {
		Wait,
		Enter,
		Fight,
		Dying,
		Finished,
	};

	enum DoorState {
		DoorOff = 0,
		DoorClosed = 1,
		DoorCracked = 2,
		DoorFlameOpen = 3,
		DoorFlameClosing = 4,
	};

	enum KnightState {
		KnightHidden = 0,
		KnightDescend = 2,
		KnightCharge = 3,
	};

	// 8스테이지 문
	struct Door {
		int nState = 0;    // 0 꺼짐/끝, 1 닫힌 채 깜빡임, 2 막 부서짐, 3 불꽃(열림), 4 불꽃(닫힘)
		int nDamage = 0;
		int nPic = 0;
		int nColor = 15;
		int nClock = 0;
	};

	static int Px(const int v) { return v >> 8; }

	void UpdateTracker(const int nPlayerX, const Waves::Env& env); // 1/5/6/8 스테이지
	void ChooseTarget(const Waves::Env& env);
	void UpdateSatellites(const Waves::Env& env, Waves& waves); // 1/8 스테이지
	void UpdateSpring(const int nGainY, const int nGainX);
	void UpdateKnight(const Waves::Env& env, Waves& waves);
	void UpdateDoors(const Waves::Env& env, Waves& waves);
	void UpdateTongue(const Waves::Env& env, const bool bDying);
	void SpawnKnight();
	void AimKnight(const Waves::Env& env);
	bool MoveKnight();
	void StartDying();
	bool AddDamage(const int nDamage);

	bool IsDoorOpen(const int nIdx) const;
	Render::Point DoorPos(const int nIdx) const;
	bool BreakDoor(const int nIdx);

	int m_nStage = 1;
	Phase m_phase = Phase::Enter;
	int m_nY = 0;
	int m_nX = 0;
	int m_nVY = 0;
	int m_nVX = 0;
	int m_nDamage = 0;
	int m_nHP = 0;
	int m_nTimer = 0;
	int m_nWait = 0;
	int m_nDir = 0;
	int m_nTargetX = 0;
	int m_nClock = 0;
	int m_nFrame = 0;
	int m_nDeathTick = 0;

	// 1스테이지
	int m_aSatelliteClock[3] = {};
	int m_nSatelliteCount = 0;
	// 2스테이지
	int m_nThrows = 0;
	// 3스테이지
	int m_nMouthClock = 0;
	bool m_bClosed = false;
	// 5스테이지
	int m_nRayCount = 0;
	// 6스테이지
	bool m_bTongueIdle = true;
	int m_nTongueClock = 0;
	int m_nTongueLen = 0;
	int m_nTongueX = 0;
	// 7스테이지
	int m_nKnightState = KnightHidden;
	int m_nChargeTimer = 0;
	int m_aMinionClock[5] = {};
	// 8스테이지
	Door m_aDoor[6];
	int m_nDoorsOpened = 0;
};
