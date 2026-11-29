#pragma once

// 적과 적탄은 2프레임에 한 번(홀수 프레임) 움직인다.
class Waves {
public:
	static constexpr int ENEMY_SLOTS = 7;
	static constexpr int BULLET_SLOTS = 8;

	// KnightmareGame이 매 틱 채워 넘기는 게임 상태
	struct Env {
		uint64_t nFrame = 0;          // 프레임 카운터
		int nClock = 0;               // 로직 시계
		int nPlayerX = 0;
		int nPlayerY = 0;
		bool bPlayerAlive = true;
		bool bPlayerShotFlying = false;
		bool bFreeze = false;
		bool bBoss = false;
		bool bGate = false;
		int nStep = 0;
		int nStageIdx0 = 0;           // 0-base index
		bool bHard = false;           // 2회차 (미구현)
		int nPlayerDirX = 0;
	};

	enum class Guard { Normal = 0, Shield = 1, Transparent = 2, Crush = 3 };

	enum EnemyType : uint8_t {
		Devil, BatA, BatB, BatC, Angel, SorcererA, Shitoruke, Bone,
		Ghost, BlueKnight, Fire, Thunder, Cloud, SorcererB, Pto, Zombie,
	};

	enum : uint8_t {
		NoFormation = 255,
		GeneratorEmpty = 0,
	};

	enum EnemyState : uint8_t {
		EnemyFree = 0,
		EnemyInit = 1,
	};

	enum BulletState : uint8_t {
		BulletFree = 0,
		BulletFlying = 1,
		BulletBlast = 2,
		BulletPopped = 3,
	};

	enum Burst : uint8_t {
		BlueKnightArrow = 1,
		Aimed88A = 2,
		Aimed88B = 3,
		Aimed96A = 4,
		Fan4 = 5,
		BoneShot = 6,
		Ring6 = 7,
		Aimed96B = 8,
		Aimed96C = 9,
		Fan7 = 10,
		Fuse = 11,
		TwinDown = 12,
		Aimed152A = 13,
		Aimed152B = 14,
		BossBone = 15,
	};

	// 편대 올킬 보너스
	struct Popup {
		int nScore = 0;
		int x = 0;
		int y = 0;
	};

	void Init(const std::vector<uint16_t>& vScript);
	void Restart();

	void Update(const Env& env);

	struct ShotTarget {
		Render::Rect rc;
		bool bPierce = false;
		bool bUsed = false;
	};
	void HitByShots(std::vector<ShotTarget>& vShot, const Env& env, const bool bMinions = false);
	void HitBossBones(std::vector<ShotTarget>& vShot);
	bool HitPlayer(const Env& env, const Guard guard, const bool bImmune, int& nShieldHP, const bool bMinions = false);
	bool UpdateBullets(const Env& env, const Guard guard, const bool bImmune, int& nShieldHP);

	void KillAll(const Env& env);
	void Sweep(const Env& env);
	void ClearBullets();

	// 보스가 쓰는 것들
	void FireBossBurst(const int nBurst, const int y, const int x, const Env& env);
	bool ThrowBone(const int y, const int x, const int vx);
	enum class Minion : uint8_t { None = 0, Satellite = 1, Knight = 2 };
	bool SpawnMinion(const Minion kind, const int nSlot, const int y, const int x);
	void StepMinions(const Env& env);
	void SetBossPos(const int y, const int x) { m_nBossY = y; m_nBossX = x; }
	void ClearEnemies();

	void Draw(const Render::Point origin, const Env& env) const;

	// 이번 틱에 얻은 점수
	int TakeScore();
	int CountAlive() const;

private:
	struct Enemy {
		uint8_t st = 0;
		uint8_t type = 0;
		uint8_t typeByte = 0;
		uint16_t y = 0;
		uint16_t x = 0;
		int16_t vy = 0;
		int16_t vx = 0;
		uint8_t spr = 0;
		uint8_t hp = 0;
		uint8_t tY = 0;
		uint8_t tX = 0;
		uint8_t timer = 0;
		uint8_t flag = 0;
		uint8_t form = NoFormation;
		int nSub12 = 0;
		uint8_t hits7 = 0;
		uint8_t lap = 0;
		int nDeathTick = 0;
		bool bSweepScore = false;
		uint8_t flapSound = 0;
		Minion minion = Minion::None;
	};

	struct Generator {
		uint8_t type = 0;
		uint8_t count = 0;
		uint8_t wait = 0;
		uint8_t burstLeft = 0;
		uint8_t burstSize = 0;
		uint8_t burstTimer = 0;
		uint8_t spawned = 0;
		bool bNeedPatterns = false;
	};

	struct Bullet {
		uint8_t st = 0;
		uint8_t burst = 0;
		uint16_t y = 0;
		uint16_t x = 0;
		int16_t vy = 0;
		int16_t vx = 0;
		uint8_t pattern = 0;
		int nAnim = 0;
		int nFuse = 0;
		int nX0 = 0;
		int nPhase = 0;
	};

	struct Formation {
		uint8_t spawned = 0;
		uint8_t expected = 0;
		uint8_t killed = 0;
	};

	void RunGenerator(const Env& env);
	void ReleaseEnemies(const Env& env);
	bool SpawnFromGenerator(Generator& gen, const Env& env);
	void StepEnemy(const int nIdx, const Env& env);
	void StepDying(Enemy& e, const Env& env);
	bool Move(Enemy& e);
	void ShootCheck(const int nIdx, const Env& env);
	void FireBurst(const Enemy& e, const int nBurst, const Env& env);
	void LaunchBurst(const int nBurst, const uint16_t y, const uint16_t x, const Env& env);
	void StepBones();
	void StepBullet(Bullet& b, const Env& env);
	bool CollideBullet(Bullet& b, const Env& env, const Guard guard, const bool bImmune, int& nShieldHP);
	void Kill(Enemy& e, const bool bSweep);
	void Free(Enemy& e);

	bool CanBeShot(const Enemy& e, const Env& env) const;
	Render::Rect EnemyBox(const Enemy& e) const;
	static int SignedY(const uint16_t y);

	std::vector<uint16_t> m_vScript;
	int m_nScriptIdx = 0;
	uint8_t m_nTimer = 0;
	Generator m_aGen[2];
	Enemy m_aEnemy[ENEMY_SLOTS];
	uint8_t m_aShotCnt[ENEMY_SLOTS] = {};
	Bullet m_aBullet[BULLET_SLOTS];
	Formation m_aForm[4];
	int m_nFormId = 0;
	int m_nFormPlayerX = 0;
	int m_nPopupTimer = 0;
	Popup m_formPopup;
	int m_nScore = 0;
	int m_nBossY = 0;
	int m_nBossX = 0;
	uint32_t m_nRand = 12345;
};
