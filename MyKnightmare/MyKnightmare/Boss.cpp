#include "stdafx.h"
#include "Boss.h"
#include "GameMath.h"
#include "Sprites.h"
#include "Sound.h"
#include "Weapon.h"

namespace {

	constexpr int HP[8] = { 20, 30, 30, 45, 45, 45, 60, 0 };
	constexpr int TIMER[8] = { 3600, 3600, 7200, 7200, 7200, 7200, 0, 0 };
	constexpr int8_t WEAK[7][4] = {                                          // [a][b][c][d]
		{ -14, 26, -8, 16 }, { 0, 16, 0, 16 }, { -2, 14, -5, 17 }, { 1, 11, -7, 5 },
		{ -12, 28, -14, 12 }, { -11, 29, -8, 18 }, { 6, 6, 6, 12 },
	};
	constexpr int CONTACT[8][4] = {                                          // [w][h][dy][dx]
		{ 36, 36, 2, 2 }, { 26, 32, -4, -5 }, { 8, 8, 16, 16 }, { 26, 32, 3, -9 },
		{ 36, 32, 13, 2 }, { 36, 37, 8, 2 }, { 12, 12, -6, -6 }, { 32, 32, 8, 8 },
	};
	constexpr int WEAPON_ADJ[12] = { 4, 4, 13, 13, 5, 13, 10, 10, 5, 5, 5, 5 }; // 첫 바이트
	constexpr int WEAPON_DAMAGE[12] = { 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2 };

	// 8스테이지 문 (위치 주기)
	constexpr int DOOR_POS[6][2] = { { -4, 16 }, { 2, 3 }, { 2, 29 }, { 12, 16 }, { 18, 3 }, { 18, 29 } };
	constexpr int DOOR_PERIOD[6] = { 128, 48, 112, 160, 128, 224 };
	constexpr int DOOR_HITS[6] = { 64, 20, 20, 20, 20, 20 };
	constexpr int DOOR_PATTERN[12] = { 144, 140, 132, 140, 144, 140, 136, 140, 72, 80, 84, 148 };
	// TMS9918 팔레트 (문 색)
	constexpr Render::Color MSX_COLOR[16] = {
		{ 0, 0, 0 }, { 0, 0, 0 }, { 33, 200, 66 }, { 94, 220, 120 }, { 84, 85, 237 }, { 125, 118, 252 }, { 212, 82, 77 }, { 66, 235, 245 },
		{ 252, 85, 84 }, { 255, 121, 120 }, { 212, 193, 84 }, { 230, 206, 128 }, { 33, 176, 59 }, { 201, 91, 186 }, { 204, 204, 204 }, { 255, 255, 255 },
	};

	// 격파 불꽃 위치 ([dy][dx])
	constexpr int FLAME_POS[5][2] = { { 0, 0 }, { 8, -16 }, { 18, 16 }, { 26, 20 }, { 31, -6 } };

	constexpr int TARGET_OFS[3][3] = { { 0, 0, 0 }, { 224, 16, 32 }, { 208, 16, 48 } };
	int VariantOf(const int nStage) { return (nStage == 5) ? 1 : (nStage == 6) ? 2 : 0; }

	constexpr int DEATH_FLASH = 64;
	constexpr int DEATH_TICKS = 208;

	bool InRect(const int x, const int y, const Render::Rect& rc) {
		return x >= rc.x && x < rc.x + rc.w && y >= rc.y && y < rc.y + rc.h;
	}

	bool Overlap(const Render::Rect& a, const Render::Rect& b) {
		// 양 끝 포함
		return a.x <= b.x + b.w && b.x <= a.x + a.w && a.y <= b.y + b.h && b.y <= a.y + a.h;
	}

	int MulSigned(const int d, const int nGain) {
		const int v = (std::abs(d) * nGain) >> 3;
		return (d < 0) ? -v : v;
	}

	const char* ColorByDamage(const int nDamage, const int nStep1, const int nStep2, const char* sz0, const char* sz1, const char* sz2) {
		return (nDamage < nStep1) ? sz0 : (nDamage < nStep2) ? sz1 : sz2;
	}

}

Boss::Boss(const int nStage) : m_nStage(std::clamp(nStage, 1, MAX_STAGE)) {
	m_nHP = HP[m_nStage - 1];
	m_nTimer = TIMER[m_nStage - 1];
	m_nY = -40 << 8; // 216
	switch (m_nStage) {
	case 2:
	case 3:
	case 4:
		m_nX = 120 << 8;
		break;
	case 7:
		m_phase = Phase::Wait;
		break;
	case 8:
		m_nX = 104 << 8;
		for (int nIdx = 0; nIdx < 6; ++nIdx)
			m_aDoor[nIdx].nState = (nIdx == 0) ? DoorOff : DoorClosed;
		break;
	default:
		m_nX = 112 << 8;
		break;
	}
}

// ---------------------------------------------------------------- 갱신

void Boss::Update(const Waves::Env& env, Waves& waves) {
	const uint64_t fr = env.nFrame;
	waves.SetBossPos(GetY(), GetX());
	m_nClock = env.nClock;
	if (m_nStage == 3 && (m_phase == Phase::Enter || m_phase == Phase::Fight)) {
		// 시계를 +1 하고 64의 배수면 0으로 되돌리며 방향 표시를 뒤집는다
		m_nMouthClock = (m_nMouthClock + 1) & 0xFF;
		if ((m_nMouthClock & 0x3F) == 0) {
			m_nMouthClock = 0;
			m_bClosed = !m_bClosed;
		}
	}

	switch (m_phase) {
	case Phase::Wait:
		if (env.nStep >= CAMERA_START_ROW - CAMERA_STOP_ROW) {
			m_nY = 224 << 8;
			m_phase = Phase::Fight;
		}
		return;

	case Phase::Enter:
		if ((env.nClock & 0x3F) == 1) {
			m_nY += 8 << 8;
			if (GetY() >= 32) {
				m_nY = 32 << 8;
				m_phase = Phase::Fight;
				switch (m_nStage) {
				case 1:
				case 5:
				case 6:
				case 8:
					ChooseTarget(env);
					break;
				case 2:
					m_nVY = 256;
					m_nVX = 384;
					break;
				case 3:
				case 4:
					m_nVY = 256;
					m_nVX = 640;
					break;
				default:
					break;
				}
			}
		}
		return;

	case Phase::Dying:
		if (m_nStage == 6 && !m_bTongueIdle)
			UpdateTongue(env, true);
		if (m_nDeathTick + 1 == DEATH_FLASH) {
			Sound::PlayBgm(Sound::Music::BossFanfare, false);
			if (m_nStage == 1 || m_nStage == 5 || m_nStage == 6)
				m_nX += 18 << 8;
		}	
		if (++m_nDeathTick >= DEATH_TICKS)
			m_phase = Phase::Finished;
		return;

	case Phase::Finished:
		return;

	case Phase::Fight:
		break;
	}

	++m_nFrame;

	if (m_nTimer > 0 && --m_nTimer == 0) {
		StartDying();
		waves.ClearEnemies();
		waves.ClearBullets();
		return;
	}

	const bool bVolley = (fr & 0x1F) == 0; // 32프레임마다

	switch (m_nStage) {
	case 1:
		UpdateSatellites(env, waves);
		if (bVolley)
			waves.FireBossBurst(Waves::Aimed96B, GetY() + 12, GetX() + 10, env);
		UpdateTracker(env.nPlayerX, env);
		break;

	case 2:
		UpdateSpring(64, 1);
		// 16프레임마다 뼈를 던진다: 왼쪽 두 번, 오른쪽 두 번
		if ((fr & 0x0F) == 0 && waves.ThrowBone(GetY() + 16, GetX() + 4, (m_nThrows & 2) ? 384 : -384))
			++m_nThrows;
		break;

	case 3:
		UpdateSpring(8, 2);
		if (!m_bClosed && bVolley)
			waves.FireBossBurst(Waves::Fan7, GetY(), GetX(), env);
		break;

	case 4:
		UpdateSpring(8, 2);
		if (bVolley)
			waves.FireBossBurst(Waves::Fuse, GetY(), GetX(), env);
		break;

	case 5:
		if ((env.nClock & 0x7F) == 0) {
			++m_nRayCount; // 홀수면 광선: 128프레임 켜짐 / 128프레임 꺼짐
			if (m_nRayCount & 1)
				Sound::PlayEffect(Sound::Se::BossRay);
		}
		if (bVolley)
			waves.FireBossBurst(Waves::TwinDown, GetY() + 12, GetX() + 10, env);
		UpdateTracker(env.nPlayerX, env);
		break;

	case 6:
		UpdateTongue(env, false);
		if (bVolley)
			waves.FireBossBurst(Waves::Aimed152A, GetY() + 12, GetX() + 10, env);
		UpdateTracker(env.nPlayerX, env);
		break;

	case 7:
		UpdateKnight(env, waves);
		// 구간 시계 & 31 == 0마다 1번 묶음
		if ((env.nClock & 0x1F) == 0 && m_nKnightState != KnightHidden)
			waves.FireBossBurst(Waves::BlueKnightArrow, GetY(), GetX(), env);
		break;

	case 8:
		// 8스테이지에도 위성 셋
		UpdateSatellites(env, waves);
		UpdateTracker(env.nPlayerX, env);
		UpdateDoors(env, waves);
		break;
	}
}

void Boss::UpdateSatellites(const Waves::Env& env, Waves& waves) {
	if (env.nClock & 1)
		return;
	static constexpr int AT[3] = { 58, 255, 170 };
	for (int nIdx = 0; nIdx < 3; ++nIdx) {
		m_aSatelliteClock[nIdx] = (m_aSatelliteClock[nIdx] + 1) & 0xFF;
		if (m_aSatelliteClock[nIdx] == AT[nIdx] && waves.SpawnMinion(Waves::Minion::Satellite, nIdx, 16, 127 + ((m_nSatelliteCount + 1) & 1)))
			++m_nSatelliteCount;
	}
	waves.StepMinions(env);
}

void Boss::ChooseTarget(const Waves::Env& env) {
	const int x = GetX();
	if (m_nStage == 8) {
		m_nTargetX = env.nPlayerX & 0xF8;
		const int nCurrent = ((x & 0xF8) + 16) & 0xFF;
		m_nDir = (nCurrent == m_nTargetX) ? 0 : (nCurrent < m_nTargetX) ? 1 : -1;
		return;
	}
	const int nPlayerCol = env.nPlayerX & 0xFC;
	const int nCurrent = ((x & 0xFC) + 12) & 0xFF;
	int nHeading = (nCurrent == nPlayerCol) ? 0 : (nCurrent < nPlayerCol) ? 1 : -1;
	const int nVariant = VariantOf(m_nStage);
	if (nVariant != 0 && nHeading == 0)
		nHeading = 1;
	m_nDir = nHeading;
	m_nTargetX = (TARGET_OFS[nVariant][nHeading + 1] + nPlayerCol) & 0xFF;
}

void Boss::UpdateTracker(const int nPlayerX, const Waves::Env& env) {
	(void)nPlayerX;
	// 1/5/6스테이지와 8스테이지의 이동
	if (m_nWait > 0) {
		if (--m_nWait == 0)
			ChooseTarget(env); // 기다림이 끝나면 바로 새 목표
		return;
	}
	const bool bStage8 = (m_nStage == 8);
	int x = GetX();
	const int nCurrent = (bStage8 ? ((x & 0xF8) + 16) : ((x & 0xFC) + 12)) & 0xFF;
	if (nCurrent == m_nTargetX) {
		m_nWait = 80;
		return;
	}
	x += m_nDir;
	const int nMax = bStage8 ? 176 : 191;
	int nBounce = 0;
	if (x < 32) {
		x = 32;
		nBounce = 80;
	}
	else if (x >= nMax) {
		x = nMax;
		nBounce = 136;
	}
	m_nX = (x << 8) | (m_nX & 0xFF);
	if (nBounce == 0)
		return;
	if (bStage8 || m_nStage == 1) {
		m_nWait = 80;
	}
	else {
		m_nDir = -m_nDir;
		m_nTargetX = nBounce;
	}
}

void Boss::UpdateSpring(const int nGainY, const int nGainX) {
	m_nVY = static_cast<int16_t>(m_nVY + MulSigned(static_cast<int8_t>(32 - GetY()), nGainY));
	m_nY += m_nVY;
	m_nVX = static_cast<int16_t>(m_nVX + MulSigned(static_cast<int8_t>(120 - GetX()), nGainX));
	m_nX += m_nVX;
}

void Boss::UpdateTongue(const Waves::Env& env, const bool bDying) {
	if (m_bTongueIdle) {
		if (bDying)
			return;
		const int d = (GetX() + 26 - env.nPlayerX) & 0xFF;
		if (d < 5 || (env.nFrame & 0x7F) == 0) {
			m_bTongueIdle = false;
			Sound::PlayEffect(Sound::Se::BossTongue);
			m_nTongueLen = 1;
			m_nTongueX = (GetX() + 24) & 0xFF;
		}
		return;
	}
	m_nTongueClock = (m_nTongueClock + 1) & 0xFF;
	if ((m_nTongueClock & 3) == 0)
		++m_nTongueLen;
	if (m_nTongueLen >= 21) {
		m_bTongueIdle = true;
		m_nTongueLen = 0;
	}
}

void Boss::SpawnKnight() {
	m_nY = (32 << 8) | (m_nY & 0xFF);
	m_nX = (126 << 8) | (m_nX & 0xFF);
	m_nVY = static_cast<int16_t>(256 | (m_nVY & 0xFF));
	m_nKnightState = KnightDescend;
}

void Boss::AimKnight(const Waves::Env& env) {
	int nVY = 0, nVX = 0, nVY128 = 0;
	GameMath::SinCos(GameMath::AngleTo(GetY(), GetX(), env.nPlayerY + 8, env.nPlayerX + 8), nVY, nVX, nVY128);
	if (m_nDamage >= 40) {
		nVY *= 2;
		nVX *= 2;
	}
	else if (m_nDamage >= 20) {
		nVY += nVY >> 1;
		nVX += nVX >> 1;
	}
	m_nVY = static_cast<int16_t>(nVY);
	m_nVX = static_cast<int16_t>(nVX);
	m_nChargeTimer = 48;
}

bool Boss::MoveKnight() {
	m_nY = (m_nY + m_nVY) & 0xFFFF;
	if (GetY() >= 168 && GetY() < 232) {
		m_nY = (224 << 8) | (m_nY & 0xFF);
		m_nKnightState = KnightHidden;
		return false;
	}
	m_nX = (m_nX + m_nVX) & 0xFFFF;
	if (((GetX() - 8) & 0xFF) >= 240) {
		m_nY = (224 << 8) | (m_nY & 0xFF);
		m_nKnightState = KnightHidden;
		return false;
	}
	return true;
}

void Boss::UpdateKnight(const Waves::Env& env, Waves& waves) {
	if (env.nClock & 1)
		return;

	if (env.nClock == 14 && m_nKnightState == KnightHidden)
		SpawnKnight();
	if (m_nKnightState == KnightDescend) {
		if (MoveKnight() && GetY() >= 56) {
			AimKnight(env);
			m_nKnightState = KnightCharge;
		}
	}
	else if (m_nKnightState == KnightCharge) {
		if (MoveKnight() && --m_nChargeTimer == 0)
			AimKnight(env);
	}

	static constexpr int AT[5] = { 255, 204, 153, 102, 51 };
	for (int nIdx = 0; nIdx < 5; ++nIdx) {
		m_aMinionClock[nIdx] = (m_aMinionClock[nIdx] + 1) & 0xFF;
		if (m_aMinionClock[nIdx] == AT[nIdx])
			waves.SpawnMinion(Waves::Minion::Knight, nIdx, 32, 126);
	}
	waves.StepMinions(env);
}

bool Boss::IsDoorOpen(const int nIdx) const {
	const Door& door = m_aDoor[nIdx];
	return door.nState == DoorClosed && (door.nPic & 0xFB) == 2;
}

Render::Point Boss::DoorPos(const int nIdx) const {
	return { (GetX() & 0xF8) + DOOR_POS[nIdx][1], GetY() + DOOR_POS[nIdx][0] };
}

bool Boss::BreakDoor(const int nIdx) {
	Sound::PlayEffect(Sound::Se::EnemyDown);
	// 여섯째가 열리면 보스가 죽는다
	Door& door = m_aDoor[nIdx];
	if (++m_nDoorsOpened >= 6) {
		door.nState = DoorOff;
		StartDying();
		return true;
	}
	door.nColor = 9;
	door.nClock = 32;
	door.nState = DoorFlameOpen;
	return false;
}

void Boss::UpdateDoors(const Waves::Env& env, Waves& waves) {
	for (int nIdx = 0; nIdx < 6; ++nIdx) {
		Door& door = m_aDoor[nIdx];
		switch (door.nState) {
		case DoorClosed: {
			const int nMask = (m_nDoorsOpened < 2) ? 63 : (m_nDoorsOpened < 4) ? 31 : 15;
			if (IsDoorOpen(nIdx) && (door.nClock & nMask) == 0) {
				const Render::Point pt = DoorPos(nIdx);
				waves.FireBossBurst(Waves::Aimed152B, pt.y + 9, pt.x + 6, env);
			}
			door.nColor = (door.nDamage < 6) ? 15 : (door.nDamage < 11) ? 7 : (door.nDamage < 16) ? 10 : (door.nDamage < 21) ? 9 : 8;
			const int P = DOOR_PERIOD[nIdx];
			if (door.nClock == 0) {
				door.nClock = P;
				door.nPic ^= 1;
				break;
			}
			if (door.nClock == P - 8) {
				door.nPic = (door.nPic & 2) ^ 2;
				if ((door.nPic & 2) == 0)
					door.nClock = 32;
			}
			door.nClock = (door.nClock - 1) & 0xFF;
			if ((door.nClock & 0x0F) == 0)
				door.nPic ^= 4;
			break;
		}
		case DoorFlameOpen:
			door.nPic = (door.nClock & 2) ? 9 : 8;
			if (--door.nClock == 0) {
				door.nClock = 32;
				door.nState = DoorFlameClosing;
			}
			break;
		case DoorFlameClosing:
			door.nPic = (door.nClock & 2) ? 10 : 9;
			if (--door.nClock == 0) {
				door.nPic = 11;
				door.nColor = 6;
				door.nState = DoorOff;
				if (m_nDoorsOpened == 5)
					m_aDoor[0].nState = DoorClosed;
			}
			break;
		default:
			break;
		}
	}
}

void Boss::StartDying() {
	Sound::PlayEffect(Sound::Se::BossDefeat);
	m_phase = Phase::Dying;
	m_nDeathTick = 0;
	if (m_nStage == 2) {
		m_nY -= 16 << 8;
	}
	else if (m_nStage == 7) {
		m_nY -= 16 << 8;
		m_nX -= 16 << 8;
	}
	else if (m_nStage == 8) {
		m_nX += 24 << 8; // 여섯째 문이 열리면
	}
}

bool Boss::AddDamage(const int nDamage) {
	m_nDamage += nDamage;
	if (m_nHP > 0 && m_nDamage >= m_nHP) {
		StartDying();
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- 판정

Boss::ShotHit Boss::HitByShot(const int nShotX, const int nShotY, const int nWeaponValue) {
	if (m_phase != Phase::Fight)
		return ShotHit::None;
	const int nValue = std::clamp(nWeaponValue, 0, 11);
	const int nAdj = WEAPON_ADJ[nValue];
	const int nDamage = WEAPON_DAMAGE[nValue];
	const int bx = GetX();
	const int by = GetY();

	if (m_nStage == 8) {
		for (int nIdx = 0; nIdx < 6; ++nIdx) {
			if (!IsDoorOpen(nIdx))
				continue;
			const Render::Point pt = DoorPos(nIdx);
			const Weapon::Spec& spec = Weapon::GetSpec(nValue);
			if (!Overlap({ nShotX, nShotY, spec.nBoxW, spec.nBoxH }, { pt.x + 1, pt.y + 4, 14, 8 }))
				continue;
			Door& door = m_aDoor[nIdx];
			door.nDamage += nDamage;
			if (door.nDamage >= DOOR_HITS[nIdx] && BreakDoor(nIdx))
				return ShotHit::Killed;
			return ShotHit::Damaged;
		}
		return ShotHit::None;
	}

	if (m_nStage == 7 && m_nKnightState == KnightHidden)
		return ShotHit::None;

	const int8_t* w = WEAK[m_nStage - 1];
	const bool bWeak = ((nShotX - bx + w[0] + nAdj) & 0xFF) < ((w[1] + w[0] + nAdj) & 0xFF) && ((nShotY - by + w[2]) & 0xFF) < w[3];

	if (m_nStage == 3 && m_bClosed) {
		if (((nShotX - bx + 3 + nAdj) & 0xFF) < ((19 + 3 + nAdj) & 0xFF) && ((nShotY - by - 2) & 0xFF) < 26)
			return ShotHit::Deflected;
		return ShotHit::None;
	}
	if (!bWeak)
		return ShotHit::None;
	if (m_nStage == 5 && (m_nRayCount & 1))
		return ShotHit::Deflected;
	return AddDamage(nDamage) ? ShotHit::Killed : ShotHit::Damaged;
}

bool Boss::TouchesPlayer(const Render::Rect& rcPlayer) const {
	if (m_nStage == 6 && !m_bTongueIdle && m_nTongueLen > 0) {
		static constexpr int PROBE[6][2] = { { 1, 4 }, { 1, 11 }, { 8, 2 }, { 8, 13 }, { 14, 4 }, { 14, 11 } };
		const int px = rcPlayer.x - 3;
		const int py = rcPlayer.y - 3;
		const int nCol = m_nTongueX >> 3;
		const int nRows = std::min({ m_nTongueLen, 16, 22 - 10 });
		for (const auto& p : PROBE) {
			const int ty = Pixel::FloorDiv(py + p[0], 8);
			const int tx = ((px + p[1]) & 0xFF) >> 3;
			if (ty >= 10 && ty < 10 + nRows && (tx == nCol || tx == nCol + 1))
				return true;
		}
	}
	if (m_phase != Phase::Fight && m_phase != Phase::Enter)
		return false;
	if (m_nStage == 7 && m_nKnightState == KnightHidden)
		return false;
	const int bx = GetX();
	const int by = GetY();
	const int* c = CONTACT[m_nStage - 1];
	if (Overlap(rcPlayer, { bx + c[3], by + c[2], c[0], c[1] }))
		return true;

	switch (m_nStage) {
	case 3:
		if (m_bClosed)
			return Overlap(rcPlayer, { bx - 3, by + 2, 22, 24 });
		return Overlap(rcPlayer, { bx - 12, by + 1, 40, 14 }) || Overlap(rcPlayer, { bx - 4, by + 14, 15, 16 });
	default:
		return false;
	}
}

// ---------------------------------------------------------------- 그리기

void Boss::Draw(const Render::Point origin, const uint64_t tickCur) const {
	if (m_phase == Phase::Wait || m_phase == Phase::Finished)
		return;

	const int bx = GetX();
	const int by = GetY();
	const bool bGone = (m_phase == Phase::Dying && m_nDeathTick >= DEATH_FLASH);
	const Render::Color tint = COLOR_WHITE;
	const int x = origin.x + bx;
	const int y = origin.y + by;
	const int tx = origin.x + (bx & ~7);
	const int ty = origin.y + Pixel::FloorDiv(by, 8) * 8;

	switch (m_nStage) {
	case 1:
		if (!bGone)
			Sprites::Draw(Sprites::Get((m_nClock & 0x10) ? Spr::Boss1Frame1 : Spr::Boss1Frame0), tx, ty, tint);
		break;
	case 2:
		if (!bGone) {
			Sprites::Draw(Spr::Boss2Shadow, x, y);
			Sprites::Draw(Sprites::Get(std::string(Spr::Boss2Prefix) + ColorByDamage(m_nDamage, 10, 20, "white", "yellow", "cyan")), x, y, tint);
		}
		break;
	case 3:
		if (!bGone) {
			const char* szColor = ColorByDamage(m_nDamage, 10, 20, "white", "yellow", "lightblue");
			const std::string sPose = m_bClosed ? "c" : ((m_nMouthClock & 4) ? "b" : "a");
			Sprites::Draw(Spr::Boss3Shadow, x, y);
			Sprites::Draw(Sprites::Get(Spr::Boss3Prefix + sPose + "_" + szColor), x, y, tint);
		}
		break;
	case 4:
		if (!bGone) {
			Sprites::Draw(Spr::Boss4Shadow, x, y);
			Sprites::Draw(Sprites::Get(std::string(Spr::Boss4Prefix) + ColorByDamage(m_nDamage, 15, 30, "darkred", "lightblue", "grey")), x, y, tint);
		}
		break;
	case 5:
		if (!bGone)
			Sprites::Draw(Sprites::Get((m_nClock & 0x10) ? Spr::Boss5Frame1 : Spr::Boss5Frame0), tx, ty, tint);
		if (m_phase == Phase::Fight && (m_nRayCount & 1))
			Sprites::Draw(Spr::Boss5Flash, tx, ty);
		break;
	case 6:
		if (!bGone)
			Sprites::Draw(Sprites::Get((m_nClock & 0x10) ? Spr::Boss6Frame1 : Spr::Boss6Frame0), tx, ty, tint);
		if (!m_bTongueIdle) {
			const int nLen = std::min(m_nTongueLen, 16);
			for (int nRow = 0; nRow < nLen && 80 + nRow * 8 < VIEW_H; ++nRow) {
				char sz[24];
				sprintf_s(sz, "boss6_tongue_%02d", 16 - nLen + nRow);
				Sprites::Draw(sz, origin.x + (m_nTongueX & ~7), origin.y + 80 + nRow * 8);
			}
		}
		break;
	case 7:
		if (!bGone && (m_nKnightState != KnightHidden || m_phase == Phase::Dying)) {
			const char* szColor = (tickCur & 4) ? "white" : ColorByDamage(m_nDamage, 20, 40, "white", "darkblue", "darkred");
			Sprites::Draw(Sprites::Get(std::string((tickCur & 8) ? Spr::Boss7BPrefix : Spr::Boss7APrefix) + szColor), x, y, tint);
		}
		break;
	case 8:
		if (!bGone)
			Sprites::Draw(Sprites::Get((tickCur & 4) ? Spr::Boss8Frame1 : Spr::Boss8Frame0), tx, ty, tint);
		for (int nIdx = 0; nIdx < 6 && !bGone; ++nIdx) {
			const Door& door = m_aDoor[nIdx];
			const Render::Point pt = DoorPos(nIdx);
			const int dx = origin.x + pt.x;
			const int dy = origin.y + pt.y;
			const int nPattern = DOOR_PATTERN[std::clamp(door.nPic, 0, 11)];
			const Render::Color col = MSX_COLOR[door.nColor & 15];
			char sz[32];
			switch (nPattern) {
			case 144:
				break;
			case 72:
			case 80:
			case 84:
				sprintf_s(sz, "fx_flame_%02X_lightred", nPattern);
				Sprites::Draw(sz, dx, dy);
				break;
			default:
				sprintf_s(sz, "boss8_door_%02X_white", nPattern);
				Sprites::Draw(Sprites::Get(sz), dx, dy, col);
				break;
			}
		}
		break;
	}

	if (bGone) {
		enum { HEAD, BODY, TAIL, NONE };
		const int nSeg = std::min(2, (m_nDeathTick - DEATH_FLASH) / 48);
		const bool bAlt = (tickCur & 8) != 0;
		const int nPart = (nSeg == 0) ? (bAlt ? BODY : HEAD) : (nSeg == 1) ? (bAlt ? BODY : TAIL) : (bAlt ? NONE : TAIL);
		for (const auto& pos : FLAME_POS) {
			const int fx = x + pos[1];
			const int fy = y + pos[0];
			switch (nPart) {
			case HEAD:
				Sprites::Draw(Spr::FxFlame48Darkred, fx, fy);
				Sprites::Draw(Spr::FxFlame44Yellow, fx + 4, fy + 5);
				break;
			case BODY:
				Sprites::Draw(Spr::FxFlame50Darkred, fx, fy);
				Sprites::Draw(Spr::FxFlame4CYellow, fx + 2, fy + 8);
				break;
			case TAIL:
				Sprites::Draw(Spr::FxFlame54Darkred, fx, fy);
				break;
			default:
				break;
			}
		}
	}
}
