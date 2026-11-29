#include "stdafx.h"
#include "Waves.h"
#include "GameTables.h"
#include "Sprites.h"
#include "GameMath.h"
#include "Sound.h"

namespace {

	using GameMath::SinCos;
	using GameMath::AngleTo;

	namespace KnightState { enum : int { Descend = 2, Charge = 3 }; }
	namespace DevilState { enum : int { Descend = 2, Windup = 3, Linger = 4, Leave = 5 }; }
	namespace BatCState { enum : int { Cross = 2, Rise = 3 }; }
	namespace AngelState { enum : int { Descend = 2, Veer = 3 }; }
	namespace SorcererAState { enum : int { Descend = 2, FirstRise = 3, Dip = 4, SecondRise = 5, Leave = 6 }; }
	namespace BoneState { enum : int { Launch = 2, Walk = 3, Collapsing = 4, Collapsed = 5, Dormant = 6, Reassemble = 7 }; }
	namespace GhostState { enum : int { GoingLeft = 2, GoingRight = 3 }; }
	namespace BlueKnightState { enum : int { Descend = 2, Sidestep = 3 }; }
	namespace FireState { enum : int { FlyIn = 2, Loop = 3, Leave = 4 }; }
	namespace CloudState { enum : int { Drift = 2, Lunge = 3, Chase = 4 }; }
	namespace SorcererBState { enum : int { Chase = 2, Flicker = 3 }; }
	namespace ZombieState { enum : int { Walk = 2, Split = 3, Scatter = 4, Chase = 5 }; }

	constexpr uint8_t SPRITE_BASE[16] = { 6, 9, 9, 9, 11, 13, 15, 17, 22, 24, 26, 5, 28, 30, 32, 34 };

	int S8(const int v) { return static_cast<int8_t>(static_cast<uint8_t>(v)); }
	int16_t S16(const int v) { return static_cast<int16_t>(static_cast<uint16_t>(v)); }
	uint8_t Hi(const uint16_t v) { return static_cast<uint8_t>(v >> 8); }
	uint16_t FromPx(const int nPx) { return static_cast<uint16_t>((nPx & 0xFF) << 8); }

	int BcdToInt(const uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

	bool OverlapIncl(const Render::Rect& a, const Render::Rect& b) {
		return a.x <= b.x + b.w && b.x <= a.x + a.w && a.y <= b.y + b.h && b.y <= a.y + a.h;
	}

	std::string EnemyFrameName(const int nType, const int nSpr) {
		char sz[32];
		sprintf_s(sz, "enemy_t%02d_%d", nType, nSpr - SPRITE_BASE[nType]);
		return sz;
	}

	std::string BulletFrameName(const int nPattern) {
		switch (nPattern) {
		case 12:
			return Spr::ShotArrow;
		default: {
			char sz[16];
			sprintf_s(sz, "eshot_%02X", nPattern);
			return sz;
		}
		}
	}

}

void Waves::Init(const std::vector<uint16_t>& vScript) {
	m_vScript = vScript;
	m_nScriptIdx = 0;
	std::fill(std::begin(m_aShotCnt), std::end(m_aShotCnt), uint8_t{ 0 });
	Restart();
	m_nScriptIdx = 0;
}

void Waves::Restart() {
	for (Generator& gen : m_aGen)
		gen = Generator{};
	for (Enemy& e : m_aEnemy)
		e = Enemy{};
	for (Bullet& b : m_aBullet)
		b = Bullet{};
	for (Formation& f : m_aForm)
		f = Formation{};
	std::fill(std::begin(m_aShotCnt), std::end(m_aShotCnt), uint8_t{ 0 });
	m_nTimer = 0;
	m_nFormId = 0;
	m_nPopupTimer = 0;
	m_nScore = 0;

	int nIdx = m_nScriptIdx - 2;
	while (nIdx >= 0 && (m_vScript[nIdx] & 0x0F) != 0)
		--nIdx;
	m_nScriptIdx = std::max(0, nIdx + 1);
}

int Waves::TakeScore() {
	const int nScore = m_nScore;
	m_nScore = 0;
	return nScore;
}

int Waves::CountAlive() const {
	int n = 0;
	for (const Enemy& e : m_aEnemy)
		n += (e.st != EnemyFree) ? 1 : 0;
	return n;
}

int Waves::SignedY(const uint16_t y) {
	const int v = Hi(y);
	return (v >= 224) ? v - 256 : v;
}

// ---------------------------------------------------------------- 생성기

void Waves::Update(const Env& env) {
	StepBones(); // 2스테이지 보스의 뼈

	// 적과 적탄은 홀수 프레임
	if ((env.nClock & 1) == 0) {
		if ((env.nClock & 0x3F) != 0 && !env.bBoss) {
			for (Generator& gen : m_aGen)
				gen.bNeedPatterns = false;
		}
		return;
	}

	if (m_nPopupTimer > 0 && --m_nPopupTimer == 0)
		m_formPopup = Popup{};

	if (!env.bFreeze && !env.bBoss && !m_vScript.empty()) {
		RunGenerator(env);
		if (env.nStep < 200)
			ReleaseEnemies(env);
	}

	for (int nIdx = 0; nIdx < ENEMY_SLOTS; ++nIdx) {
		Enemy& e = m_aEnemy[nIdx];
		if (e.st == EnemyFree)
			continue;
		if (e.st >= Table::DYING_STATE[e.type]) {
			StepDying(e, env);
			continue;
		}
		if (env.bFreeze)
			continue;
		if (e.minion != Minion::None)
			continue;
		StepEnemy(nIdx, env);
	}
}

void Waves::RunGenerator(const Env& env) {
	if (!env.bGate) {
		m_nTimer = 0;
		return;
	}
	if ((env.nFrame & 0x1E) != 0)
		return;
	if ((m_nTimer & 0x7F) != 0) {
		--m_nTimer;
		return;
	}
	if (!(m_nTimer & 0x80)) {
		if (m_aGen[0].type != GeneratorEmpty || m_aGen[1].type != GeneratorEmpty)
			return;
		for (const Enemy& e : m_aEnemy) {
			if (e.st != EnemyFree)
				return;
		}
	}

	Generator* pGen = nullptr;
	for (Generator& gen : m_aGen) {
		if (gen.type == GeneratorEmpty) {
			pGen = &gen;
			break;
		}
	}
	if (!pGen)
		return;

	*pGen = Generator{};
	const uint16_t entry = m_vScript[m_nScriptIdx];
	const uint8_t b1 = static_cast<uint8_t>(entry >> 8);
	const uint8_t b2 = static_cast<uint8_t>(entry & 0xFF);
	pGen->type = b1;
	pGen->count = b2 >> 4;
	if (env.bHard && pGen->count != 1)
		pGen->count += 2;
	m_nTimer = static_cast<uint8_t>(((b2 & 0x0F) * 2) | ((b1 & 0x20) ? 128 : 0));
	pGen->bNeedPatterns = (b1 != 0);
	if (++m_nScriptIdx >= static_cast<int>(m_vScript.size()))
		m_nScriptIdx = 0;
	if (b1 & 0x40)
		pGen->burstSize = Table::FORM_SIZE[b1 & 0x0F];
}

void Waves::ReleaseEnemies(const Env& env) {
	for (Generator& gen : m_aGen) {
		if (gen.type == GeneratorEmpty)
			continue;
		if (gen.bNeedPatterns)
			continue;
		const int nType = gen.type & 0x0F;
		if (gen.burstLeft == 0) {
			if (gen.wait != 0) {
				--gen.wait;
				continue;
			}
			if (gen.type & 0x40) {
				gen.burstLeft = gen.burstSize;
				continue;
			}
			SpawnFromGenerator(gen, env);
		}
		else {
			if (gen.burstTimer != 0) {
				--gen.burstTimer;
				continue;
			}
			gen.burstTimer = Table::FORM_SPACING[nType];
			--gen.burstLeft;
			SpawnFromGenerator(gen, env);
		}
	}
}

bool Waves::SpawnFromGenerator(Generator& gen, const Env& env) {
	int nSlot = -1;
	for (int nIdx = 0; nIdx < ENEMY_SLOTS; ++nIdx) {
		if (m_aEnemy[nIdx].st == EnemyFree) {
			nSlot = nIdx;
			break;
		}
	}
	if (nSlot < 0)
		return false;

	const int nType = gen.type & 0x0F;
	const bool bForm = (gen.type & 0x40) != 0;
	Enemy& e = m_aEnemy[nSlot];
	const uint16_t oldY = e.y;
	const uint16_t oldX = e.x;
	const uint8_t oldFlag = e.flag;
	e = Enemy{};
	m_aShotCnt[nSlot] = 0;
	e.flag = oldFlag;
	e.st = EnemyInit;
	e.type = static_cast<uint8_t>(nType);
	e.typeByte = gen.type;
	e.form = NoFormation;

	if (bForm) {
		Formation& f = m_aForm[m_nFormId];
		const int nMember = f.spawned++;
		f.expected = (Table::FORM_SIZE[nType] == 1) ? 255 : Table::FORM_SIZE[nType];
		e.form = static_cast<uint8_t>((m_nFormId << 4) | (nMember & 0x0F));
		if (nMember == 0)
			m_nFormPlayerX = env.nPlayerX;
	}

	e.y = static_cast<uint16_t>((Table::START_Y[nType] << 8) | (oldY & 0xFF));
	const int k = gen.spawned;
	int x = 0;
	if (k != 0) {
		x = Table::SPAWN_X[k & 7];
	}
	else {
		const int nRefX = bForm ? m_nFormPlayerX : env.nPlayerX;
		x = (nRefX >= 135) ? 80 : 176;
	}
	e.x = static_cast<uint16_t>(((x & 0xFF) << 8) | (oldX & 0xFF));
	gen.wait = Table::GROUP_SPACING[nType];

	if (gen.burstLeft != 0)
		return true;
	if (bForm) {
		m_nFormId = (m_nFormId + 1) & 3;
		m_aForm[m_nFormId] = Formation{};
	}
	if (++gen.spawned >= gen.count)
		gen = Generator{};
	return true;
}

// ---------------------------------------------------------------- 적 움직임

bool Waves::Move(Enemy& e) {
	e.y = static_cast<uint16_t>(e.y + e.vy);
	const int yi = Hi(e.y);
	if (yi >= 168 && yi < 232) {
		Free(e);
		return false;
	}
	e.x = static_cast<uint16_t>(e.x + e.vx);
	if (((Hi(e.x) - 8) & 0xFF) >= 240) {
		Free(e);
		return false;
	}
	return true;
}

void Waves::Free(Enemy& e) {
	const uint16_t y = e.y;
	const uint16_t x = e.x;
	const uint8_t flag = e.flag;
	e = Enemy{};
	e.y = static_cast<uint16_t>((224 << 8) | (y & 0xFF));
	e.x = x;
	e.flag = flag;
}

void Waves::StepEnemy(const int nIdx, const Env& env) {
	Enemy& e = m_aEnemy[nIdx];
	const int px = env.nPlayerX;
	const int py = env.nPlayerY;
	const uint64_t fr = env.nFrame;

	auto ResetState = [&]() {
		e.vy = e.vx = 0;
		e.tY = e.tX = 0;
		e.timer = 0;
		e.flag = 0;
		e.hp = 1;
	};
	auto pullX = [&](const int c) { e.vx = S16(e.vx - (S8(Hi(e.x) - e.tX) >> c)); };
	auto pullY = [&](const int c) { e.vy = S16(e.vy - (S8(Hi(e.y) - e.tY) >> c)); };
	auto AnimateSprite = [&](const int base) { e.spr = static_cast<uint8_t>(base + ((fr & 8) ? 1 : 0)); };
	// 박쥐 날갯짓 소리
	auto flap = [&]() {
		if (Sound::IsEffectVoiceBusy(Sound::Se::BatFlapB))
			return;
		Sound::PlayEffect((e.flapSound & 1) ? Sound::Se::BatFlapB : Sound::Se::BatFlapA);
		e.flapSound ^= 1;
	};
	auto shoot = [&]() { ShootCheck(nIdx, env); };
	auto up = [&]() { ++e.st; };
	auto down = [&]() { --e.st; };
	auto setX = [&](const int nPx) { e.x = static_cast<uint16_t>(((nPx & 0xFF) << 8) | (e.x & 0xFF)); };
	auto aim = [&](const int nTargetY, const int nTargetX, const int mulY, const int mulX) {
		int nVY = 0, nVX = 0, nVY128 = 0;
		SinCos(AngleTo(Hi(e.y), Hi(e.x), nTargetY, nTargetX), nVY, nVX, nVY128);
		e.vy = S16(nVY * mulY);
		e.vx = S16(nVX * mulX);
	};
	const int y = Hi(e.y);
	const int x = Hi(e.x);

	if (e.minion == Minion::Knight) {
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.vy = 256;
			e.spr = 24;
			e.hp = 3;
			up();
			break;
		case KnightState::Descend:
			shoot();
			AnimateSprite(24);
			if (!Move(e))
				return;
			if (Hi(e.y) >= 56) {
				aim(py + 8, px + 8, 2, 2);
				up();
			}
			break;
		default:
			shoot();
			AnimateSprite(24);
			Move(e);
			break;
		}
		return;
	}

	switch (e.type) {
	case Devil: // 데빌
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.vx = (x < 128) ? 512 : -512;
			e.vy = 1536;
			e.spr = 6;
			up();
			break;
		case DevilState::Descend:
			if (!Move(e))
				return;
			if (Hi(e.y) >= 8 && Hi(e.y) < 192 && ((py - Hi(e.y)) & 0xFF) < 80) {
				e.timer = 32;
				up();
			}
			break;
		case DevilState::Windup:
			AnimateSprite(7);
			if (--e.timer == 0) {
				FireBurst(e, Fan4, env);
				e.timer = 8;
				up();
			}
			break;
		case DevilState::Linger:
			AnimateSprite(7);
			if (--e.timer == 0) {
				e.vy = -1536;
				e.spr = 6;
				up();
			}
			break;
		case DevilState::Leave:
			Move(e);
			break;
		}
		break;

	case BatA: // 박쥐 A
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 304;
			e.spr = 9;
			e.tX = 128;
			for (int nCol = 0; nCol < 6; ++nCol) {
				if (x == Table::BAT_COLS[nCol]) {
					e.vx = S16(Table::BAT_VX[nCol] * 256);
					up();
					break;
				}
			}
		}
		else {
			pullX(0);
			flap();
			AnimateSprite(9);
			shoot();
			Move(e);
		}
		break;

	case BatB: // 박쥐 B
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 512;
			e.spr = 9;
			const int c = (e.form == NoFormation) ? px : m_nFormPlayerX;
			if (c >= 128) {
				e.vx = 896;
				e.tX = 32;
				setX(16);
			}
			else {
				e.vx = -896;
				e.tX = 224;
				setX(240);
			}
			up();
		}
		else {
			pullX(1);
			flap();
			AnimateSprite(9);
			shoot();
			Move(e);
		}
		break;

	case BatC: // 박쥐 C
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = -64;
			e.spr = 9;
			e.tY = 48;
			e.tX = 128;
			if (x < 128) {
				e.vx = 768;
				setX(16);
			}
			else {
				e.vx = -768;
				setX(240);
			}
			up();
		}
		else if (e.st == BatCState::Cross) {
			flap();
			AnimateSprite(9);
			shoot();
			if (!Move(e))
				return;
			if (std::abs(Hi(e.x) - 128) < 5) {
				e.vy = 0;
				up();
			}
		}
		else {
			pullY(1);
			pullX(1);
			flap();
			AnimateSprite(9);
			shoot();
			Move(e);
		}
		break;

	case Angel: // 엔젤
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 592;
			e.spr = 11;
			up();
		}
		else {
			AnimateSprite(11);
			shoot();
			if (!Move(e))
				return;
			const int ny = Hi(e.y);
			if (e.st == AngelState::Descend && ny >= 8 && ny < 192 && ((py - ny) & 0xFF) < 80) {
				e.vx = (px >= Hi(e.x)) ? 639 : S16(64897);
				up();
			}
		}
		break;

	case SorcererA: { // 소서러 A
		auto mv = [&](const bool bSpring) {
			if (bSpring) {
				pullX(1);
				pullY(1);
			}
			AnimateSprite(13);
			shoot();
			return Move(e);
		};
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.vy = 768;
			e.spr = 13;
			setX((x < 128) ? 32 : 224);
			up();
			break;
		case SorcererAState::Descend:
			if (!mv(false))
				return;
			if (Hi(e.y) >= 80 && Hi(e.y) < 224) {
				e.tY = 80;
				e.tX = (Hi(e.x) >= 128) ? 144 : 112;
				up();
			}
			break;
		case SorcererAState::FirstRise:
			if (!mv(true))
				return;
			if (Hi(e.y) < 79) {
				e.tX = 128;
				e.vx = 0;
				up();
			}
			break;
		case SorcererAState::Dip:
			if (!mv(true))
				return;
			if (Hi(e.y) >= 80) {
				e.tX = (Hi(e.x) >= 128) ? 112 : 144;
				e.vx = 0;
				up();
			}
			break;
		case SorcererAState::SecondRise:
			if (!mv(true))
				return;
			if (Hi(e.y) < 79) {
				e.vx = 0;
				up();
			}
			break;
		default:
			mv(false);
			break;
		}
		break;
	}

	case Shitoruke: // 싯토루케
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 160;
			e.spr = 15;
			e.hp = 5;
			up();
		}
		else {
			AnimateSprite(15);
			shoot();
			Move(e);
		}
		break;

	case Bone: // 본
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.spr = 17;
			e.hits7 = 4;
			e.lap = 0;
			if (x < 128) {
				setX(32);
				e.flag = 0;
			}
			else {
				setX(224);
				e.flag = 1;
			}
			up();
			break;
		case BoneState::Launch:
			e.vx = (e.flag == 0) ? Table::BONE_VX_RIGHT[e.lap] : Table::BONE_VX_LEFT[e.lap];
			e.vy = Table::BONE_VY[e.lap];
			up();
			break;
		case BoneState::Walk:
			AnimateSprite(17);
			shoot();
			if (!Move(e))
				return;
			if ((e.flag == 0 && Hi(e.x) >= 224) || (e.flag == 1 && Hi(e.x) < 33)) {
				e.flag ^= 1;
				down();
			}
			break;
		case BoneState::Collapsed: // 무너짐
			if (--e.timer == 0) {
				e.timer = 6;
				if (++e.spr >= 21) {
					e.st = BoneState::Dormant;
					e.timer = 32;
				}
			}
			break;
		case BoneState::Dormant:
			if (--e.timer == 0) {
				Sound::PlayEffect(Sound::Se::BoneRevive);
				e.st = BoneState::Reassemble;
				e.timer = 6;
			}
			break;
		case BoneState::Reassemble: // 다시 조립
			if (--e.timer == 0) {
				e.timer = 6;
				if (--e.spr <= 19) {
					e.lap = static_cast<uint8_t>(std::min(e.lap + 1, 3));
					e.st = BoneState::Launch;
				}
			}
			break;
		}
		break;

	case Ghost: { // 고스트
		auto mv8 = [&]() {
			pullX(0);
			e.spr = (e.vx < 0) ? 23 : 22;
			shoot();
			return Move(e);
		};
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 304;
			e.spr = 22;
			if (x < 128) {
				e.tX = 24;
				setX(24);
				e.st = GhostState::GoingRight;
				e.vx = 1536;
			}
			else {
				e.tX = 232;
				setX(232);
				e.st = GhostState::GoingLeft;
				e.vx = -1536;
			}
		}
		else if (e.st == GhostState::GoingLeft) {
			if (!mv8())
				return;
			if (Hi(e.x) >= 233) {
				e.vx = 1536;
				setX(24);
				e.tX = 24;
				up();
			}
		}
		else {
			if (!mv8())
				return;
			if (Hi(e.x) < 23) {
				e.vx = -1536;
				setX(232);
				e.tX = 232;
				down();
			}
		}
		break;
	}

	case BlueKnight: // 블루 나이트
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 256;
			e.spr = 24;
			e.hp = 3;
			up();
		}
		else if (e.st == BlueKnightState::Descend) {
			shoot();
			AnimateSprite(24);
			if (!Move(e))
				return;
			const int ny = Hi(e.y);
			if (ny < 192 && ((py - ny) & 0xFF) < 64) {
				e.vx = (Hi(e.x) < 128) ? 288 : S16(65248);
				e.vy = 0;
				e.timer = 48;
				up();
			}
		}
		else {
			shoot();
			AnimateSprite(24);
			if (!Move(e))
				return;
			if (--e.timer == 0) {
				e.vx = 0;
				e.vy = 384;
			}
		}
		break;

	case Fire: { // 파이어
		auto mv10 = [&](const bool bY) {
			pullX(0);
			if (bY)
				pullY(0);
			AnimateSprite(26);
			shoot();
			return Move(e);
		};
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.vy = 512;
			e.spr = 26;
			e.tY = 80;
			if (x < 128) {
				e.vx = S16(64128);
				e.tX = 176;
				setX(240);
			}
			else {
				e.vx = 1408;
				e.tX = 80;
				setX(16);
			}
			up();
			break;
		case FireState::FlyIn:
			if (!mv10(false))
				return;
			if (Hi(e.y) >= 56) {
				e.tY = 104;
				e.tX = 128;
				e.vx = (Hi(e.x) >= 128) ? 1152 : S16(64384);
				e.vy = 256;
				up();
			}
			break;
		case FireState::Loop:
			if (!mv10(true))
				return;
			if (Hi(e.y) < 56) {
				if (Hi(e.x) >= 128) {
					e.tX = 80;
					e.vx = S16(64288);
				}
				else {
					e.tX = 176;
					e.vx = 1248;
				}
				e.tY = 80;
				e.vy = S16(65024);
				up();
			}
			break;
		default:
			mv10(false);
			break;
		}
		break;
	}

	case Thunder: // 썬더
		if (e.st == EnemyInit) {
			ResetState();
			e.spr = 5;
			aim(Table::THUNDER_ROW[(fr >> 2) & 3], px + 8, 8, 5);
			up();
		}
		else {
			shoot();
			Move(e);
		}
		break;

	case Cloud: // 클라우드
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.vy = 128;
			e.spr = 28;
			e.tY = 16;
			e.nSub12 = 0;
			if (x < 128) {
				setX(16);
				e.vx = 256;
			}
			else {
				setX(240);
				e.vx = -256;
			}
			up();
			break;
		case CloudState::Drift:
			pullY(0);
			AnimateSprite(28);
			if (!Move(e))
				return;
			e.nSub12 += 32;
			if (e.nSub12 > 255) {
				e.nSub12 &= 255;
				++e.tY;
			}
			if (Hi(e.y) < 96) {
				if (Hi(e.x) < 24)
					e.vx = 256;
				else if (Hi(e.x) >= 232)
					e.vx = -256;
			}
			break;
		case CloudState::Lunge: // 맞으면 플레이어에게 돌진
			aim(py + 8, px + 8, 8, 5);
			up();
			break;
		default:
			AnimateSprite(28);
			Move(e);
			break;
		}
		break;

	case SorcererB: // 소서러 B
		if (e.st == EnemyInit) {
			ResetState();
			e.spr = 30;
			e.flag = 1;
			aim(py + 8, px + 8, 1, 1);
			up();
		}
		else if (e.st == SorcererBState::Chase) {
			AnimateSprite(30);
			if ((fr & 0x3E) == 0)
				Sound::PlayEffect(Sound::Se::SorcererB);
			shoot();
			if (!Move(e))
				return;
			if (!(e.flag & 1))
				e.spr = 0;
			const int b = env.bPlayerShotFlying ? 0 : 1;
			if ((e.flag & 1) ^ b) {
				e.flag ^= 1;
				e.timer = 8;
				up();
			}
		}
		else {
			AnimateSprite(30);
			if ((fr & 0x3E) == 0)
				Sound::PlayEffect(Sound::Se::SorcererB);
			shoot();
			if (!Move(e))
				return;
			if (e.timer & 1)
				e.spr = 0;
			if (--e.timer == 0)
				down();
		}
		break;

	case Pto: // 프토
		if (e.st == EnemyInit) {
			ResetState();
			e.vy = 128;
			e.spr = 32;
			up();
		}
		else {
			AnimateSprite(32);
			shoot();
			Move(e);
		}
		break;

	case Zombie: // 좀비
		switch (e.st) {
		case EnemyInit:
			ResetState();
			e.spr = 34;
			aim(py + 8, px + 8, 1, 1);
			up();
			break;
		case ZombieState::Walk:
			AnimateSprite(34);
			shoot();
			Move(e);
			break;
		case ZombieState::Split: { // 맞으면 둘로 갈라진다
			ResetState();
			e.vx = S16(63744);
			e.timer = 4;
			up();
			for (int nOther = 0; nOther < ENEMY_SLOTS; ++nOther) {
				if (m_aEnemy[nOther].st == EnemyFree) {
					m_aEnemy[nOther] = e;
					m_aShotCnt[nOther] = 0;
					m_aEnemy[nOther].vx = 1792;
					break;
				}
			}
			break;
		}
		case ZombieState::Scatter:
			AnimateSprite(36);
			shoot();
			if (!Move(e))
				return;
			setX(std::clamp<int>(Hi(e.x), 24, 231));
			if (--e.timer == 0) {
				aim(py + 8, px + 8, 2, 2);
				up();
			}
			break;
		default:
			AnimateSprite(36);
			shoot();
			Move(e);
			break;
		}
		break;
	}
	(void)y;
}

void Waves::StepDying(Enemy& e, const Env& env) {
	static constexpr uint8_t PAIR[3][2] = { { 1, 2 }, { 2, 3 }, { 3, 0 } };
	const int nPhase = e.nDeathTick / 6;
	if (nPhase >= 3) {
		// 편대 올킬 보너스 +1000
		if (e.form != NoFormation && env.bPlayerAlive) {
			Formation& f = m_aForm[(e.form >> 4) & 3];
			if (++f.killed == f.expected) {
				m_nScore += SCORE_FORMATION;
				m_formPopup = { 1000, Hi(e.x), SignedY(e.y) };
				m_nPopupTimer = 8;
			}
		}
		Free(e);
		return;
	}
	e.spr = PAIR[nPhase][(env.nFrame >> 1) & 1];
	++e.nDeathTick;
}

void Waves::Kill(Enemy& e, const bool bSweep) {
	if (!bSweep)
		Sound::PlayEffect(Sound::Se::EnemyDown);
	const int nScore = BcdToInt(bSweep ? Table::SCORE_SWEEP[e.type] : Table::SCORE[e.type]) * 10;
	if (nScore > 0)
		m_nScore += nScore;
	e.st = Table::DYING_STATE[e.type];
	e.nDeathTick = 0;
	e.spr = 1;
}

// ---------------------------------------------------------------- 적 공격

void Waves::ShootCheck(const int nIdx, const Env& env) {
	const Enemy& e = m_aEnemy[nIdx];
	if (Hi(e.y) >= 192)
		return;
	const bool bEarly = env.nStageIdx0 < 3;
	int n = Table::SHOT_COUNT[e.type];
	if (bEarly)
		--n;
	uint8_t& cnt = m_aShotCnt[nIdx];
	if (bEarly && cnt == 255)
		return;
	++cnt;
	for (int i = 0; i < n; ++i) {
		if (cnt == Table::SHOT_LIST[e.type][i]) {
			FireBurst(e, Table::BURST[e.type], env);
			return;
		}
	}
}

void Waves::FireBurst(const Enemy& e, const int nBurst, const Env& env) {
	// 플레이어와 가로/세로 24 안이면 쏘지 않는다
	const int ey = Hi(e.y);
	const int ex = Hi(e.x);
	if (std::abs(env.nPlayerY + 8 - ey) < 24 || std::abs(env.nPlayerX + 8 - ex) < 24)
		return;
	const bool bFast = env.bHard || env.nStageIdx0 >= 4;
	if (!bFast) {
		if (!(e.typeByte & 0x80))
			return;
		if (e.form != NoFormation && (e.form & 1))
			return;
	}
	if (!env.bPlayerAlive)
		return;
	LaunchBurst(nBurst, e.y, e.x, env);
}

void Waves::FireBossBurst(const int nBurst, const int y, const int x, const Env& env) {
	if (env.bPlayerAlive)
		LaunchBurst(nBurst, FromPx(y), FromPx(x), env);
}

void Waves::LaunchBurst(const int nBurst, const uint16_t ey16, const uint16_t ex16, const Env& env) {
	const int ey = Hi(ey16);
	const int ex = Hi(ex16);
	const bool bFast = env.bHard || env.nStageIdx0 >= 4;

	static constexpr int SHOTS[15] = { 0, 1, 1, 1, 1, 4, 1, 6, 1, 1, 7, 1, 2, 1, 1 };
	const int nShots = SHOTS[std::clamp(nBurst, 0, 14)];
	int nFree = 0;
	for (const Bullet& b : m_aBullet)
		nFree += (b.st == BulletFree) ? 1 : 0;
	if (nShots == 0 || nFree < nShots)
		return;

	const int nAim = AngleTo(ey, ex, env.nPlayerY + 8, env.nPlayerX + 8);
	const uint8_t code = Table::BULLET_SPEED[(nBurst - 1) * 2 + (bFast ? 1 : 0)];

	auto add = [&](const int nAngle, const uint8_t pattern) {
		for (Bullet& b : m_aBullet) {
			if (b.st != BulletFree)
				continue;
			b = Bullet{};
			b.st = BulletFlying;
			b.burst = static_cast<uint8_t>(nBurst);
			b.y = ey16;
			b.x = ex16;
			b.pattern = pattern;
			if (nBurst == Ring6)
				return &b;
			int nVY = 0, nVX = 0, nVY128 = 0;
			SinCos(nAngle, nVY, nVX, nVY128);
			int mul = 4;
			switch (code & 0x0F) {
			case 2:
				mul = 2;
				break;
			case 3:
				mul = 3;
				break;
			default:
				break;
			}
			b.vy = S16(nVY * mul);
			b.vx = S16(nVX * mul);
			if ((code & 0x0F) == 2 && (code & 0x80))
				b.vx = S16(b.vx + nVY128);
			return &b;
		}
		return static_cast<Bullet*>(nullptr);
	};

	switch (nBurst) {
	case BlueKnightArrow: // 블루 나이트 화살
		add(nAim, Table::ARROW_PATTERN[(nAim >> 4) & 0x0F]);
		break;
	case Aimed88A:
	case Aimed88B:
		add(nAim, 88);
		break;
	case Aimed96A:
		add(nAim, 96);
		break;
	case Fan4: // 4발 부채꼴
		for (int i = 0; i < 4; ++i)
			add(nAim - 24 + 16 * i, 96);
		break;
	case BoneShot: // 뼈
		add(nAim, 100);
		break;
	case Ring6: // 6방향 고정
		for (int i = 0; i < 6; ++i) {
			Bullet* pB = add(0, 88);
			if (pB) {
				pB->vy = Table::RING6[i * 2];
				pB->vx = Table::RING6[i * 2 + 1];
			}
		}
		break;
	case Aimed96B:
		add(nAim, 96);
		break;
	case Fan7: // 7발 부채꼴
		for (int i = 0; i < 7; ++i)
			add(nAim - 42 + 10 * (i + 1), 132);
		break;
	case Fuse: // 4스테이지: 다가오면 도화선이 붙어 터진다
		add(nAim, 132);
		break;
	case TwinDown:
		for (const int dx : { -21, 21 }) {
			Bullet* pB = add(0, 96);
			if (pB) {
				pB->x = FromPx(ex + dx);
				pB->vy = 768;
				pB->vx = 0;
			}
		}
		break;
	case Aimed152A:
	case Aimed152B:
		add(nAim, 152);
		break;
	default:
		add(nAim, 96);
		break;
	}
}

bool Waves::ThrowBone(const int y, const int x, const int vx) {
	for (int nIdx = 0; nIdx < 5; ++nIdx) {
		Bullet& b = m_aBullet[nIdx];
		if (b.st != BulletFree)
			continue;
		b = Bullet{};
		b.st = BulletFlying;
		b.burst = BossBone;
		b.y = FromPx(y);
		b.x = FromPx(x);
		b.vx = static_cast<int16_t>(vx);
		b.nX0 = x & 0xFF;
		return true;
	}
	return false;
}

void Waves::StepBones() {
	for (Bullet& b : m_aBullet) {
		if (b.st != BulletFlying || b.burst != BossBone)
			continue;
		++b.nAnim;
		int a = S8(100 - Hi(b.y));
		if (a == 0)
			++b.nPhase;
		b.vy = S16(b.vy + (a >> 2));
		a = 0;
		if (!(b.nPhase & 0x80)) {
			const int c = S8(b.nX0 - Hi(b.x));
			a = c;
			if (c == 0 && b.nPhase >= 2) {
				b.nPhase |= 128;
				a = 0;
			}
		}
		b.vx = S16(b.vx + (a >> 2));
		b.y = static_cast<uint16_t>(b.y + b.vy);
		const int hy = Hi(b.y);
		if (hy >= 168 && hy < 232) {
			b = Bullet{};
			continue;
		}
		b.x = static_cast<uint16_t>(b.x + b.vx);
		const int hx = Hi(b.x);
		if (((hx - 8) & 0xFF) >= 240) {
			b = Bullet{};
			continue;
		}
		if (b.vy < 0 && ((m_nBossY - hy + 24) & 0xFF) < 56 && ((m_nBossX - hx + 48) & 0xFF) < 80)
			b = Bullet{};
	}
}

bool Waves::SpawnMinion(const Minion kind, const int nSlot, const int y, const int x) {
	if (nSlot < 0 || nSlot >= ENEMY_SLOTS || m_aEnemy[nSlot].st != EnemyFree)
		return false;
	Enemy& e = m_aEnemy[nSlot];
	e = Enemy{};
	m_aShotCnt[nSlot] = 0;
	e.st = EnemyInit;
	e.type = (kind == Minion::Knight) ? BlueKnight : Cloud;
	e.typeByte = e.type;
	e.form = NoFormation;
	e.minion = kind;
	e.y = FromPx(y);
	e.x = FromPx(x);
	return true;
}

void Waves::StepMinions(const Env& env) {
	for (int nIdx = 0; nIdx < ENEMY_SLOTS; ++nIdx) {
		const Enemy& e = m_aEnemy[nIdx];
		if (e.st == EnemyFree || e.minion == Minion::None || e.st >= Table::DYING_STATE[e.type])
			continue;
		StepEnemy(nIdx, env);
	}
}

void Waves::ClearEnemies() {
	for (Enemy& e : m_aEnemy)
		e = Enemy{};
}

void Waves::StepBullet(Bullet& b, const Env& env) {
	if (b.st == BulletFree)
		return;
	if (b.st == BulletPopped) {
		if (++b.nAnim >= 7)
			b = Bullet{};
		return;
	}
	if (b.burst == BossBone)
		return;
	if (b.st == BulletBlast) {
		if (++b.nAnim >= 12)
			b = Bullet{};
		return;
	}
	++b.nAnim;
	if (b.burst == Fuse) {
		if (b.nFuse == 0 && !(((Hi(b.y) - env.nPlayerY + 40) & 0xFF) & 0x80)) {
			m_nRand = m_nRand * 1103515245 + 12345;
			const uint8_t nAbsDX = static_cast<uint8_t>((Hi(b.x) < env.nPlayerX) ? (env.nPlayerX - Hi(b.x)) : (Hi(b.x) - env.nPlayerX));
			const uint8_t nHalfDX = static_cast<uint8_t>(static_cast<int8_t>(nAbsDX) >> 1);
			b.nFuse = static_cast<uint8_t>(((m_nRand >> 16) & 0x0F) + 8 + nHalfDX);
		}
		if (b.nFuse > 0 && (b.nFuse -= 2) <= 0) {
			b.st = BulletBlast;
			b.nAnim = 0;
			return;
		}
	}
	b.y = static_cast<uint16_t>(b.y + b.vy);
	const int yi = Hi(b.y);
	if (yi >= 168 && yi < 232) {
		b = Bullet{};
		return;
	}
	b.x = static_cast<uint16_t>(b.x + b.vx);
	if (((Hi(b.x) - 8) & 0xFF) >= 240)
		b = Bullet{};
}


void Waves::ClearBullets() {
	for (Bullet& b : m_aBullet)
		b = Bullet{};
}

// ---------------------------------------------------------------- 판정

Render::Rect Waves::EnemyBox(const Enemy& e) const {
	const int8_t* p = &Table::ENEMY_BOX[e.type * 4]; // [dy][dx][h][w]
	return { Hi(e.x) + p[1], SignedY(e.y) + p[0], static_cast<uint8_t>(p[3]), static_cast<uint8_t>(p[2]) };
}

bool Waves::CanBeShot(const Enemy& e, const Env& env) const {
	if (e.st == EnemyFree || e.st >= Table::DYING_STATE[e.type])
		return false;
	const int yi = Hi(e.y);
	if (yi >= 208 && yi <= 249)
		return false;
	switch (e.type) {
	case Devil:
		return env.bFreeze || e.st == DevilState::Windup || e.st == DevilState::Linger;
	case Bone:
		return e.st < BoneState::Collapsing;
	case Cloud:
		return e.st <= CloudState::Drift || env.bFreeze;
	case Zombie:
		return e.st <= ZombieState::Walk || e.st == ZombieState::Chase;
	default:
		return true;
	}
}

void Waves::HitByShots(std::vector<ShotTarget>& vShot, const Env& env, const bool bMinions) {
	for (Enemy& e : m_aEnemy) {
		if ((e.minion != Minion::None) != bMinions || !CanBeShot(e, env))
			continue;
		ShotTarget* pShot = nullptr;
		for (ShotTarget& shot : vShot) {
			if (!shot.bUsed && OverlapIncl(shot.rc, EnemyBox(e))) {
				pShot = &shot;
				break;
			}
		}
		if (!pShot)
			continue;
		if (!pShot->bPierce)
			pShot->bUsed = true;

		if (!env.bFreeze) {
			if (e.type == Zombie && e.st < ZombieState::Split) {
				e.st = ZombieState::Split; // 분열
				Sound::PlayEffect(Sound::Se::EnemyCrack);
				continue;
			}
			if (e.type == Bone && e.hits7 > 1) {
				// 본: 치명상이 아니면 무너진다. 100점은 본 전용 처리
				--e.hits7;
				m_nScore += 100;
				e.st = BoneState::Collapsed;
				e.spr = 19;
				e.timer = 6;
				Sound::PlayEffect(Sound::Se::EnemyCrack);
				continue;
			}
			if (e.type == Cloud) {
				e.st = CloudState::Lunge; // 돌진
				Sound::PlayEffect(Sound::Se::EnemyDown);
				continue;
			}
		}
		if (!pShot->bPierce && e.hp > 1) {
			--e.hp;
			continue;
		}
		Kill(e, env.bFreeze);
	}

	if (bMinions)
		return;
	// 본이 던진 뼈(묶음 6)는 쏴서 제거 가능
	for (ShotTarget& shot : vShot) {
		if (shot.bUsed)
			continue;
		for (Bullet& b : m_aBullet) {
			if (b.st != BulletFlying || b.burst != BoneShot)
				continue;
			if (!OverlapIncl(shot.rc, { Hi(b.x), SignedY(b.y), 10, 10 }))
				continue;
			if (!shot.bPierce)
				shot.bUsed = true;
			b.st = BulletPopped;
			b.nAnim = 0;
			Sound::PlayEffect(Sound::Se::EnemyDown);
			if (shot.bUsed)
				break;
		}
	}
}

void Waves::HitBossBones(std::vector<ShotTarget>& vShot) {
	for (Bullet& b : m_aBullet) {
		if (b.st != BulletFlying || b.burst != BossBone)
			continue;
		for (ShotTarget& shot : vShot) {
			if (shot.bUsed || !OverlapIncl(shot.rc, { Hi(b.x), SignedY(b.y), 10, 10 }))
				continue;
			shot.bUsed = true;
			b = Bullet{};
			break;
		}
	}
}

bool Waves::HitPlayer(const Env& env, const Guard guard, const bool bImmune, int& nShieldHP, const bool bMinions) {
	const Render::Rect rcPlayer = { env.nPlayerX + 3, env.nPlayerY + 3, 10, 10 };

	for (Enemy& e : m_aEnemy) {
		if ((e.minion != Minion::None) != bMinions || e.st == EnemyFree || e.st >= Table::DYING_STATE[e.type] || (e.type == Bone && e.st >= BoneState::Collapsing))
			continue;
		if (!OverlapIncl(rcPlayer, EnemyBox(e)))
			continue;
		if (guard == Guard::Transparent || bImmune)
			continue;
		if (guard == Guard::Crush) {
			Kill(e, env.bFreeze);
			continue;
		}
		e.st = Table::DYING_STATE[e.type];
		e.nDeathTick = 0;
		e.spr = 1;
		Sound::PlayEffect(Sound::Se::EnemyDown);
		return true;
	}

	return false;
}

bool Waves::CollideBullet(Bullet& b, const Env& env, const Guard guard, const bool bImmune, int& nShieldHP) {
	if (b.st != BulletFlying && b.st != BulletBlast)
		return false;
	if (guard == Guard::Transparent)
		return false;
	const Render::Rect rcPlayer = { env.nPlayerX + 3, env.nPlayerY + 3, 10, 10 };
	Render::Rect rc;
	if (b.st == BulletBlast) {
		rc = { Hi(b.x), SignedY(b.y), 16, 16 };
	}
	else if (b.burst == BossBone) {
		rc = { Hi(b.x), SignedY(b.y), 10, 10 };
	}
	else {
		const int nIdx = (b.burst - 1) * 2;
		rc = { Hi(b.x), SignedY(b.y), Table::BULLET_BOX[nIdx], Table::BULLET_BOX[nIdx + 1] };
	}
	if (guard == Guard::Shield && nShieldHP >= 0) {
		const Render::Rect rcShield = { env.nPlayerX, env.nPlayerY - 9, 16, 8 };
		if (OverlapIncl(rcShield, rc)) {
			nShieldHP -= (b.burst >= Ring6 && b.burst != BossBone) ? 4 : 1;
			if (nShieldHP < 0)
				nShieldHP = -1;
			b = Bullet{};
			Sound::PlayEffect(Sound::Se::ShieldBlock);
			return false;
		}
	}
	if (!OverlapIncl(rcPlayer, rc))
		return false;
	if (b.st == BulletFlying)
		b = Bullet{};
	return guard != Guard::Crush && !bImmune;
}

bool Waves::UpdateBullets(const Env& env, const Guard guard, const bool bImmune, int& nShieldHP) {
	bool bAlive = env.bPlayerAlive;
	if ((env.nClock & 1) == 0) {
		for (Bullet& b : m_aBullet) {
			if (b.st == BulletFlying && b.burst == BossBone && bAlive && CollideBullet(b, env, guard, bImmune, nShieldHP))
				return true;
		}
		return false;
	}
	bool bKilled = false;
	for (Bullet& b : m_aBullet) {
		if (b.st == BulletFree)
			continue;
		if (bAlive && CollideBullet(b, env, guard, bImmune, nShieldHP)) {
			bKilled = true;
			bAlive = false;
		}
		if (b.st != BulletFree)
			StepBullet(b, env);
	}
	return bKilled;
}

void Waves::KillAll(const Env& env) {
	(void)env;
	for (Enemy& e : m_aEnemy) {
		if (e.st != EnemyFree && e.st < Table::DYING_STATE[e.type])
			Kill(e, true);
	}
	ClearBullets();
}

void Waves::Sweep(const Env& env) {
	KillAll(env);
}

// ---------------------------------------------------------------- 그리기

void Waves::Draw(const Render::Point origin, const Env& env) const {
	(void)env;
	for (const Enemy& e : m_aEnemy) {
		if (e.st == EnemyFree || e.spr == 0)
			continue;
		const int x = origin.x + Hi(e.x);
		const int y = origin.y + SignedY(e.y);
		if (e.spr >= 1 && e.spr <= 3) {
			const Sprites::Frame& f = Sprites::Get(Spr::FxEnemyFlamePrefix + std::to_string(e.spr - 1));
			Sprites::Draw(f, x - f.src.w / 2, y - f.src.h / 2);
			continue;
		}
		Sprites::Draw(EnemyFrameName(e.type, e.spr), x, y);
	}

	if (m_nPopupTimer > 0) {
		const Sprites::Frame& f = Sprites::Get(Spr::Popup1000);
		Sprites::Draw(f, origin.x + m_formPopup.x - f.src.w / 2, origin.y + m_formPopup.y - f.src.h / 2);
	}

	for (const Bullet& b : m_aBullet) {
		if (b.st == BulletFree)
			continue;
		const int x = origin.x + Hi(b.x);
		const int y = origin.y + SignedY(b.y);
		if (b.st == BulletPopped) {
			Sprites::Draw(Spr::FxBurstPrefix + std::to_string(6 - std::min(b.nAnim, 6)), x - 3, y - 3);
			continue;
		}
		if (b.st == BulletBlast)
			Sprites::Draw((b.nAnim & 2) ? Spr::Boss4Piece1 : Spr::Boss4Piece0, x, y);
		else if (b.burst == BoneShot || b.burst == BossBone)
			Sprites::Draw(Spr::EshotBonePrefix + std::to_string((b.nAnim >> (b.burst == BossBone ? 2 : 0)) & 3), x, y);
		else if (b.pattern == 152 && env.bBoss)
			Sprites::Draw(Spr::Eshot98Boss, x, y);
		else
			Sprites::Draw(BulletFrameName(b.pattern), x, y);
	}
}
