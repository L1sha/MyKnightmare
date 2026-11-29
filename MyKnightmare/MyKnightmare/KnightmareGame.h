#pragma once

#include "Stage.h"
#include "Player.h"
#include "PlayerShot.h"
#include "Boss.h"
#include "Crystal.h"
#include "Waves.h"

struct TickInput {
	uint64_t tick;
	Input input;
};

struct RunState {
	int nScore = 0;
	int nLives = STARTING_LIVES;
	int nNextExtend = EXTEND_SCORE;
	PlayerPower power;
};

// 잡몹·적탄은 Waves, 보스는 Boss, 떠다니는 아이템은 Crystal, 지형·오브젝트는 Stage가 맡는다.
class KnightmareGame {
public:
	KnightmareGame(const StageData& data, const int nStageIdx, const RunState& run, const bool bExitEnabled);

	void OnKeyDown(const WPARAM wParam, const bool bRepeat);
	void OnKeyUp(const WPARAM wParam);
	void ReleaseAllKeys();
	void PlayStageMusic();
	void Update();
	void Draw(const Render::Point origin) const;

	void ReserveInput(const uint64_t tick, const Input input);
	void LoadInputs(std::list<TickInput> lInput);
	const std::list<TickInput>& GetInputList() const { return m_lInput; }
	uint64_t GetTick() const { return m_tickCur; }
	bool IsGodMode() const { return m_player.IsGodMode(); }
	void DrawHud(const Render::Point origin, const int nStageShown, const int nLivesAdd = 0) const;

	bool IsEnded() const { return m_bEnd; }
	bool IsCleared() const { return m_bCleared; }
	int GetWarpStage() const { return m_nWarpStage; } // 비밀 출구로 나가면 도착 스테이지, 아니면 0
	uint64_t GetFramesSinceB7() const { return m_tickCur - m_nB7Tick; }
	static void SetGodModeDefault(const bool bGod);
	static bool GetGodModeDefault();
	const RunState& GetRunState() const { return m_run; }
	const Stage& GetStage() const { return m_stage; }

	static Input MapKeyDown(const WPARAM wParam);
	static Input MapKeyUp(const WPARAM wParam);

private:
	enum class Phase {
		Scroll,
		Boss,
		BossDefeated,
	};

	void ApplyInput(const Input input);
	void ApplyDebugInput(const Input input);
	void UpdatePlayer();
	void UpdateItemSchedule();
	Render::Rect ShotScreenRect(const PlayerShot& shot) const;
	void ResolveBossShots();       // 매 프레임
	void ResolveBossContact();     // 매 프레임
	void ResolveEnemyHits();
	void ResolveMinionHits();     // 짝수 프레임
	void ResolveBossBones();      // 매 프레임
	std::vector<Waves::ShotTarget> ShotTargets(std::vector<PlayerShot*>& vSource);
	Waves::Guard GetGuard() const;       // 홀수 프레임
	void ResolveObjectHits();      // 짝수 프레임
	void ResolveCrystalShots();    // 짝수 프레임
	void ResolveCrystalPickup();   // 홀수 프레임
	void RemoveDead();
	void CheckPhase();
	void StartBoss();
	void OnBossDefeated();
	void OnPlayerDead();
	void AddScore(const int nScore);
	void ApplyPowerCrystal(const PowerColor color);
	void ApplyWeaponCrystal(const WeaponType weapon);
	void ApplyItem(const ItemType type);

	Waves::Env MakeWaveEnv() const;

	Stage m_stage;
	int m_nStageIdx = 1;
	RunState m_run;
	Player m_player;
	PadState m_pad;

	std::vector<PlayerShot> m_vShot;
	std::optional<Crystal> m_crystal; // 떠다니는 아이템은 한 번에 하나
	std::optional<Boss> m_boss;
	Waves m_waves;
	int m_nMountStep = 0;

	std::list<TickInput> m_lInput;
	std::list<TickInput>::iterator m_itCursor;

	uint64_t m_tickCur = 0;
	int m_nFrameOffset = 0;    // 프레임 카운터
	int m_nGraceTicks = 0;     // 일시정지에서 나온 뒤 멈춰 있는 프레임
	Phase m_phase = Phase::Scroll;
	int m_nFreezeTicks = 0;
	int m_nShotsFired = 0;
	int m_nSectionClock = 0;   // 로직 시계
	int m_nFreezeClock = 0;    // 정지 아이템 시계
	int m_nMountWait = 0;      // 죽었을 때 체크포인트에서 다시 시작
	uint64_t m_nB7Tick = 0;	   // 보스 잡고 B7 효과음 나올 때

	int m_nWarpStage = 0;
	int m_nMusicResumeTicks = 0; // 아이템 효과음이 끝나면 스테이지 곡을 다시
	bool m_bReplay = false;
	bool m_bEnd = false;
	bool m_bCleared = false;
};
