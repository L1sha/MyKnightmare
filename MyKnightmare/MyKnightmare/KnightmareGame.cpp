#include "stdafx.h"
#include "KnightmareGame.h"
#include "Weapon.h"
#include "Record.h"
#include "Sprites.h"
#include "Geometry.h"
#include "Sound.h"
#include "Paths.h"

namespace {

	bool g_bGodMode = false; // 디버그 F2

	enum : int {
		BOSS_SECTION = 9,
	};

	int Px(const int nPx) { return Pixel::FromPixel(nPx); }

	Render::Rect Inclusive(const Render::Rect& rc) { return { rc.x, rc.y, rc.w + 1, rc.h + 1 };	}

}

KnightmareGame::KnightmareGame(const StageData& data, const int nStageIdx, const RunState& run, const bool bExitEnabled)
	: m_stage(data, bExitEnabled), m_nStageIdx(nStageIdx), m_run(run), m_itCursor(m_lInput.end()) {
	m_player.Spawn(m_stage, m_run.power);
	m_player.SetGodMode(g_bGodMode);
	m_waves.Init(data.m_vWave);
}

bool KnightmareGame::GetGodModeDefault() {
	return g_bGodMode;
}

void KnightmareGame::SetGodModeDefault(const bool bGod) {
	g_bGodMode = bGod;
}

Waves::Env KnightmareGame::MakeWaveEnv() const {
	Waves::Env env;
	env.nFrame = static_cast<uint64_t>((m_tickCur + m_nFrameOffset) & 0xFF);
	env.nClock = m_nSectionClock;
	env.nPlayerX = Pixel::ToPixel(m_player.GetX()) - 8;
	env.nPlayerY = Pixel::ToPixel(m_player.GetY()) - 8 - m_stage.GetCamTopPx();
	env.bPlayerAlive = m_player.IsAlive();
	env.bPlayerShotFlying = !m_vShot.empty();
	env.bFreeze = (m_nFreezeTicks > 0);
	env.bBoss = m_boss.has_value();
	env.bGate = (m_stage.GetStep() - m_nMountStep) >= 3;
	env.nStep = m_stage.GetStep();
	env.nStageIdx0 = m_nStageIdx - 1;
	env.nPlayerDirX = (m_pad.bRight ? 1 : 0) - (m_pad.bLeft ? 1 : 0);
	return env;
}

void KnightmareGame::PlayStageMusic() {
	const StageData& data = m_stage.GetData();
	tstring sName = m_boss ? data.m_sBossMusic : data.m_sMusic;
	if (!fs::exists(Path::GetAssetDir() / _T("bgm") / (sName + _T(".mp3"))))
		sName = Sound::Music::Fallback;
	Sound::PlayBgm(sName);
}

Input KnightmareGame::MapKeyDown(const WPARAM wParam) {
	switch (wParam) {
	case VK_LEFT:
		return Input::LeftDown;
	case VK_RIGHT:
		return Input::RightDown;
	case VK_UP:
		return Input::UpDown;
	case VK_DOWN:
		return Input::DownDown;
	case VK_SPACE:
	case 'Z':
		return Input::FireDown;
	default:
		return Input::None;
	}
}

Input KnightmareGame::MapKeyUp(const WPARAM wParam) {
	switch (wParam) {
	case VK_LEFT:
		return Input::LeftUp;
	case VK_RIGHT:
		return Input::RightUp;
	case VK_UP:
		return Input::UpUp;
	case VK_DOWN:
		return Input::DownUp;
	case VK_SPACE:
	case 'Z':
		return Input::FireUp;
	default:
		return Input::None;
	}
}

void KnightmareGame::OnKeyDown(const WPARAM wParam, const bool bRepeat) {
	if (m_bEnd || bRepeat || m_bReplay)
		return;

#ifdef _DEBUG
	static constexpr std::pair<WPARAM, Input> DEBUG_KEY[] = {
		{ VK_F2, Input::DebugGod }, { VK_F3, Input::DebugBoss }, { VK_F4, Input::DebugWeapon }, { VK_F5, Input::DebugClear }, { VK_F6, Input::DebugPower },
	};
	for (const auto& [vk, in] : DEBUG_KEY) {
		if (wParam == vk) {
			ReserveInput(m_tickCur, in);
			return;
		}
	}
#endif

	const Input input = MapKeyDown(wParam);
	if (input != Input::None)
		ReserveInput(m_tickCur, input);
}

void KnightmareGame::OnKeyUp(const WPARAM wParam) {
	if (m_bEnd || m_bReplay)
		return;

	const Input input = MapKeyUp(wParam);
	if (input != Input::None)
		ReserveInput(m_tickCur, input);
}

void KnightmareGame::ReleaseAllKeys() {
	if (m_bReplay)
		return;
	for (const Input input : { Input::LeftUp, Input::RightUp, Input::UpUp, Input::DownUp, Input::FireUp })
		ReserveInput(m_tickCur, input);
}

void KnightmareGame::LoadInputs(std::list<TickInput> lInput) {
	m_lInput = std::move(lInput);
	m_itCursor = m_lInput.begin();
	m_bReplay = true;
}

void KnightmareGame::ReserveInput(const uint64_t tick, const Input input) {
	const bool bCursorAtEnd = (m_itCursor == m_lInput.end());
	m_lInput.push_back({ tick, input });

	if (bCursorAtEnd) {
		m_itCursor = m_lInput.end();
		--m_itCursor;
	}
}

void KnightmareGame::ApplyInput(const Input input) {
	switch (input) {
	case Input::LeftDown:
		m_pad.bLeft = true;
		break;
	case Input::LeftUp:
		m_pad.bLeft = false;
		break;
	case Input::RightDown:
		m_pad.bRight = true;
		break;
	case Input::RightUp:
		m_pad.bRight = false;
		break;
	case Input::UpDown:
		m_pad.bUp = true;
		break;
	case Input::UpUp:
		m_pad.bUp = false;
		break;
	case Input::DownDown:
		m_pad.bDown = true;
		break;
	case Input::DownUp:
		m_pad.bDown = false;
		break;
	case Input::PauseIn:
		m_nFrameOffset = static_cast<int>((88 - m_tickCur) & 0xFF);
		break;
	case Input::PauseOut:
		m_nGraceTicks = 60;
		break;
	case Input::FireDown:
		m_pad.bFire = true;
		m_pad.bFirePressed = true;
		break;
	case Input::FireUp:
		m_pad.bFire = false;
		break;
	default:
		ApplyDebugInput(input);
		break;
	}
}

void KnightmareGame::ApplyDebugInput(const Input input) {
#ifdef _DEBUG
	PlayerPower& power = m_player.GetPower();
	switch (input) {
	case Input::DebugGod:
		g_bGodMode = !g_bGodMode;
		m_player.SetGodMode(g_bGodMode);
		break;
	case Input::DebugBoss:
		if (m_phase == Phase::Scroll) {
			m_stage.JumpToBoss();
			m_player.Spawn(m_stage, power);
		}
		break;
	case Input::DebugWeapon: {
		const int nNext = static_cast<int>(power.weapon) + 1;
		if (nNext >= static_cast<int>(WeaponType::Count))
			power.nWeaponLv = (power.nWeaponLv % MAX_WEAPON_LV) + 1;
		power.weapon = static_cast<WeaponType>(nNext % static_cast<int>(WeaponType::Count));
		break;
	}
	case Input::DebugClear:
		m_run.power = power;
		m_bCleared = true;
		m_bEnd = true;
		break;
	case Input::DebugPower:
		power.nSpeedLv = std::min(power.nSpeedLv + 1, SPEED_LEVEL_COUNT - 1);
		power.nShieldHP = SHIELD_MAX_HP;
		break;
	default:
		break;
	}
#else
	(void)input;
#endif
}

void KnightmareGame::Update() {
	while (!m_bEnd && m_itCursor != m_lInput.end()) {
		const TickInput ti = *m_itCursor;
		if (ti.tick != m_tickCur)
			break;

		ApplyInput(ti.input);
		++m_itCursor;
	}
	if (m_bEnd)
		return;
	if (m_tickCur == 0)
		PlayStageMusic();

	// 일시정지 끝나면 60프레임 대기
	if (m_nGraceTicks > 0) {
		--m_nGraceTicks;
		++m_tickCur;
		return;
	}

	// 죽었을 때
	if (m_nMountWait > 0) {
		if (--m_nMountWait == 0)
			PlayStageMusic();
		++m_tickCur;
		return;
	}

	// 정지 아이템 중
	const bool bFrozen = (m_nFreezeTicks > 0);
	m_nSectionClock = (m_nSectionClock + 1) & 0xFF;
	if (bFrozen && --m_nFreezeTicks == 0) {
		m_nSectionClock = m_nFreezeClock;
		PlayStageMusic();
	}
	if (bFrozen && m_nFreezeTicks == 4 * 60)
		Sound::PlayEffect(Sound::Se::FreezeHurry);
	const bool bOdd = (m_nSectionClock & 1) != 0;

	// 64프레임마다 전진
	m_stage.Update(!bFrozen && (m_nSectionClock & 0x3F) == 0 && m_player.IsAlive() && m_phase != Phase::BossDefeated);

	// 보스 업데이트
	if (m_boss && !bFrozen)
		m_boss->Update(MakeWaveEnv(), m_waves);
	ResolveBossShots();
	if (m_boss && !bFrozen) {
		if (m_boss->IsFighting() && (m_nSectionClock & 1) == 0)
			ResolveMinionHits();
		ResolveBossBones();
	}

	// 포포론 업데이트
	const bool bWasAlive = m_player.IsAlive();
	if (m_phase == Phase::BossDefeated) {
		// 퇴장 걷기 후 다음 스테이지
		if (m_player.UpdateWalkOff(m_stage, m_tickCur)) {
			m_run.power = m_player.GetPower();
			m_bCleared = true;
			m_bEnd = true;
			return;
		}
	}
	else {
		UpdatePlayer();
		ResolveBossContact();
	}
	UpdateItemSchedule();

	// 웨이브 업데이트 (잡몹, 적탄 등)
	m_waves.Update(MakeWaveEnv());
	if (bOdd) {
		if (m_stage.GetStep() >= ENEMY_CLEAR_STEP && !m_boss)
			m_waves.Sweep(MakeWaveEnv());
		ResolveEnemyHits();
		ResolveCrystalPickup();
		if (m_crystal)
			m_crystal->Update();
	}
	else {
		{
			PlayerPower& power = m_player.GetPower();
			if (m_waves.UpdateBullets(MakeWaveEnv(), GetGuard(), m_player.IsGodMode(), power.nShieldHP))
				m_player.Kill();
		}
		ResolveObjectHits();
		for (PlayerShot& shot : m_vShot)
			shot.Update(m_stage, m_player.GetLeftPx(), m_player.GetTopPx());
		ResolveCrystalShots();
	}
	if (m_nMusicResumeTicks > 0 && --m_nMusicResumeTicks == 0)
		PlayStageMusic();

	AddScore(m_waves.TakeScore());
	if (bWasAlive && !m_player.IsAlive()) {
		Sound::PlayBgm(Sound::Music::Death, false);
		m_nMusicResumeTicks = 0;
	}

	RemoveDead();
	CheckPhase();
	++m_tickCur;
}

void KnightmareGame::UpdatePlayer() {
	m_player.Update(m_stage, m_pad);
	m_pad.bFirePressed = false;

	if (!m_player.ConsumeFire())
		return;

	const PlayerPower& power = m_player.GetPower();
	if (Weapon::Fire(power.weapon, power.nWeaponLv, m_player.GetLeftPx(), m_player.GetTopPx(), m_vShot)) {
		++m_nShotsFired;
		static constexpr Sound::Se SHOT_SE[6] = { Sound::Se::ArrowShot, Sound::Se::ArrowShot, Sound::Se::SwordShot, Sound::Se::BoomerangShot, Sound::Se::FireShot, Sound::Se::FireShot };
		Sound::PlayEffect(SHOT_SE[std::clamp(Weapon::ValueOf(power.weapon, power.nWeaponLv) >> 1, 0, 5)]);
	}
	else {
		m_player.OnFireBlocked();
	}
}

void KnightmareGame::UpdateItemSchedule() {
	if (m_boss || m_nFreezeTicks > 0 || m_crystal)
		return;
	const int nHalf = m_stage.GetStep() >> 1;
	for (const ItemEvent& ev : m_stage.GetData().m_vItem) {
		if ((ev.nStep >> 1) != nHalf)
			continue;
		m_crystal.emplace(ev.kind, m_player.GetLeftPx());
		break;
	}
}

Render::Rect KnightmareGame::ShotScreenRect(const PlayerShot& shot) const {
	const Render::Rect rcShot = shot.GetHitbox();
	return { Pixel::ToPixel(rcShot.x), Pixel::ToPixel(rcShot.y) - m_stage.GetCamTopPx(), std::max(1, rcShot.w / Pixel::SUB), std::max(1, rcShot.h / Pixel::SUB) };
}

void KnightmareGame::ResolveBossShots() {
	if (!m_boss)
		return;
	for (PlayerShot& shot : m_vShot) {
		if (shot.IsDead())
			continue;
		const Render::Rect rc = ShotScreenRect(shot);
		const Boss::ShotHit hit = m_boss->HitByShot(rc.x, rc.y, shot.GetValue());
		if (hit == Boss::ShotHit::None)
			continue;
		shot.Kill();
		Sound::PlayEffect(hit == Boss::ShotHit::Deflected ? Sound::Se::BossDeflect : Sound::Se::BossHit);
		if (hit == Boss::ShotHit::Killed) {
			OnBossDefeated();
			return;
		}
	}
}

void KnightmareGame::ResolveBossContact() {
	if (!m_boss || !m_player.IsAlive() || m_player.IsGodMode())
		return;
	const Render::Rect rcPlayer = { m_player.GetLeftPx() + 3, m_player.GetTopPx() - m_stage.GetCamTopPx() + 3, 10, 10 };
	if (m_boss->TouchesPlayer(rcPlayer))
		m_player.Kill();
}

std::vector<Waves::ShotTarget> KnightmareGame::ShotTargets(std::vector<PlayerShot*>& vSource) {
	vSource.clear();
	for (PlayerShot& shot : m_vShot) {
		if (!shot.IsDead())
			vSource.push_back(&shot);
	}
	std::stable_sort(vSource.begin(), vSource.end(), [](const PlayerShot* a, const PlayerShot* b) { return a->GetSlot() < b->GetSlot(); });
	std::vector<Waves::ShotTarget> vTarget;
	for (PlayerShot* pShot : vSource)
		vTarget.push_back({ ShotScreenRect(*pShot), pShot->IsPierce(), false });
	return vTarget;
}

Waves::Guard KnightmareGame::GetGuard() const {
	if (m_player.IsCrushing())
		return Waves::Guard::Crush;
	if (m_player.IsTransparent())
		return Waves::Guard::Transparent;
	if (m_player.GetPower().nShieldHP >= 0)
		return Waves::Guard::Shield;
	return Waves::Guard::Normal;
}

void KnightmareGame::ResolveEnemyHits() {
	std::vector<PlayerShot*> vSource;
	std::vector<Waves::ShotTarget> vTarget = ShotTargets(vSource);
	m_waves.HitByShots(vTarget, MakeWaveEnv());
	for (size_t nIdx = 0; nIdx < vTarget.size(); ++nIdx) {
		if (vTarget[nIdx].bUsed)
			vSource[nIdx]->Kill();
	}
	PlayerPower& power = m_player.GetPower();
	const Waves::Guard guard = GetGuard();
	if (m_player.IsAlive() && m_waves.HitPlayer(MakeWaveEnv(), guard, m_player.IsGodMode(), power.nShieldHP))
		m_player.Kill();
	if (m_waves.UpdateBullets(MakeWaveEnv(), guard, m_player.IsGodMode(), power.nShieldHP))
		m_player.Kill();
}

void KnightmareGame::ResolveMinionHits() {
	std::vector<PlayerShot*> vSource;
	std::vector<Waves::ShotTarget> vTarget = ShotTargets(vSource);
	m_waves.HitByShots(vTarget, MakeWaveEnv(), true);
	for (size_t nIdx = 0; nIdx < vTarget.size(); ++nIdx) {
		if (vTarget[nIdx].bUsed)
			vSource[nIdx]->Kill();
	}
	if (m_player.IsAlive() && m_waves.HitPlayer(MakeWaveEnv(), GetGuard(), m_player.IsGodMode(), m_player.GetPower().nShieldHP, true))
		m_player.Kill();
}

void KnightmareGame::ResolveBossBones() {
	std::vector<PlayerShot*> vSource;
	std::vector<Waves::ShotTarget> vTarget = ShotTargets(vSource);
	m_waves.HitBossBones(vTarget);
	for (size_t nIdx = 0; nIdx < vTarget.size(); ++nIdx) {
		if (vTarget[nIdx].bUsed)
			vSource[nIdx]->Kill();
	}
}

void KnightmareGame::ResolveObjectHits() {
	for (PlayerShot& shot : m_vShot) {
		if (shot.IsDead())
			continue;
		Render::Point ptObj;
		const Stage::ShotHit hit = m_stage.HitObjectAt(shot.GetHitbox(), &ptObj);
		if (hit == Stage::ShotHit::None)
			continue;
		shot.Kill();
		Sound::PlayEffect(hit == Stage::ShotHit::Damaged ? Sound::Se::BlockHit : Sound::Se::BlockBroken);
	}
	if (!m_player.IsAlive())
		return;

	const Render::Rect rcBody = m_player.GetBodyRect();
	Render::Point ptItem;
	const ItemType item = m_stage.PickupAt(rcBody, &ptItem);
	if (item != ItemType::None)
		ApplyItem(item);

	// 비밀 출구: 그대로 다음(+n) 스테이지로
	const int nWarp = m_stage.TouchExitAt(rcBody);
	if (nWarp > 0) {
		m_nWarpStage = nWarp;
		Sound::PlayBgm(Sound::Music::SecretExit, false);
		m_nB7Tick = m_tickCur - (378 - 105);
		m_run.power = m_player.GetPower();
		m_bCleared = true;
		m_bEnd = true;
		return;
	}

	// 좌우 끝에서 반대편으로 넘어감
	const int nPassage = m_stage.FindPassage(rcBody);
	if ((nPassage < 0 && m_pad.bLeft) || (nPassage > 0 && m_pad.bRight))
		m_player.Warp(nPassage);
}

void KnightmareGame::ResolveCrystalShots() {
	// 맞힐 때마다 내용물이 바뀌고 탄은 사라진다
	if (!m_crystal)
		return;
	for (PlayerShot& shot : m_vShot) {
		if (shot.IsDead())
			continue;
		const Render::Rect rc = ShotScreenRect(shot);
		if (!Geometry::Overlap({ rc.x, rc.y, rc.w + 1, rc.h + 1 }, Inclusive(m_crystal->GetScreenRect())))
			continue;
		if (!m_crystal->Hit())
			continue;
		Sound::PlayEffect(Sound::Se::CrystalHit);
		shot.Kill();
	}
}

void KnightmareGame::ResolveCrystalPickup() {
	if (!m_crystal || !m_player.IsAlive())
		return;
	const Render::Rect rcPick = { m_player.GetLeftPx(), m_player.GetTopPx() - m_stage.GetCamTopPx(), 14 + 1, 14 + 1 };
	if (!Geometry::Overlap(rcPick, Inclusive(m_crystal->GetScreenRect())))
		return;
	if (m_crystal->GetKind() == CrystalKind::Power)
		ApplyPowerCrystal(m_crystal->GetColor());
	else
		ApplyWeaponCrystal(m_crystal->GetWeapon());
	if (!m_crystal->IsEmpty()) {
		Sound::PlayBgm(Sound::Music::ItemJingle, false);
		m_nMusicResumeTicks = 102;
	}
	m_crystal.reset();
}

void KnightmareGame::RemoveDead() {
	m_vShot.erase(std::remove_if(m_vShot.begin(), m_vShot.end(), [](const PlayerShot& shot) { return shot.IsDead(); }), m_vShot.end());
	if (m_crystal && m_crystal->IsDead())
		m_crystal.reset();
}

void KnightmareGame::CheckPhase() {
	switch (m_phase) {
	case Phase::Scroll:
		if (m_stage.GetStep() >= BOSS_FLAG_STEP)
			StartBoss();
		break;
	case Phase::Boss:
		if (m_boss && m_boss->IsFinished() && m_player.IsAlive()) {
			m_phase = Phase::BossDefeated;
			m_nB7Tick = m_tickCur;
			Sound::PlayBgm(Sound::Music::GameStart, false);
		}
		break;
	case Phase::BossDefeated:
		break;
	}

	if (m_player.IsDead())
		OnPlayerDead();
}

void KnightmareGame::StartBoss() {
	m_phase = Phase::Boss;
	m_boss.emplace(m_stage.GetData().m_nStage);
	PlayStageMusic();
}

void KnightmareGame::OnBossDefeated() {
	if (m_stage.GetData().m_nStage != 8)
		AddScore(SCORE_BOSS);
	m_waves.ClearEnemies();
	m_waves.ClearBullets();
	Sound::StopBgm();
}

void KnightmareGame::OnPlayerDead() {
	m_nMusicResumeTicks = 0;
	--m_run.nLives;
	if (m_run.nLives <= 0) {
		m_run.nLives = 0;
		m_run.power = PlayerPower{};
		m_bEnd = true;
		return;
	}

	// 무기/속도/실드는 전부 초기 상태로. 체크포인트부터 다시
	m_stage.ResetToSection();
	m_nMountStep = m_stage.GetStep();
	m_waves.Restart();
	const bool bKeepBoss = m_boss && m_stage.GetSection() >= BOSS_SECTION;
	m_vShot.clear();
	m_crystal.reset();
	if (!bKeepBoss) {
		m_boss.reset();
		m_phase = Phase::Scroll;
	}
	m_nFreezeTicks = 0;
	m_nSectionClock = 0;
	m_player.Spawn(m_stage, PlayerPower{});
	m_nMountWait = 120 + 32;
}

void KnightmareGame::AddScore(const int nScore) {
	if (nScore <= 0)
		return;
	m_run.nScore = std::min(MAX_SCORE, m_run.nScore + nScore);
	// 100,000점마다 1UP
	while (m_run.nScore >= m_run.nNextExtend) {
		m_run.nLives = std::min(m_run.nLives + 1, 100);
		m_run.nNextExtend += EXTEND_SCORE;
		Sound::PlayEffect(Sound::Se::ExtraLife);
	}
	Record::SubmitScore(m_run.nScore);
}

void KnightmareGame::ApplyPowerCrystal(const PowerColor color) {
	PlayerPower& power = m_player.GetPower();
	if (color == PowerColor::Black) {
		AddScore(SCORE_CRYSTAL_BONUS);
		Sound::PlayEffect(Sound::Se::Pickup);
		return;
	}
	AddScore(SCORE_ITEM_PICKUP);
	switch (color) {
	case PowerColor::Blue:
		power.nSpeedLv = std::min(power.nSpeedLv + 1, SPEED_LEVEL_COUNT - 1);
		break;
	case PowerColor::LightBlue:
		power.nShieldHP = SHIELD_MAX_HP;
		power.nTransparentTicks = 0;
		power.nCrushTicks = 0;
		break;
	case PowerColor::White:
		// = 2, 실드 에너지 는 그대로 남아 끝나면 돌아온다
		power.nTransparentTicks = TRANSPARENT_TICKS;
		power.nCrushTicks = 0;
		break;
	case PowerColor::Red:
		power.nCrushTicks = CRUSH_TICKS;
		power.nTransparentTicks = 0;
		break;
	default:
		break;
	}
}

void KnightmareGame::ApplyWeaponCrystal(const WeaponType weapon) {
	if (weapon == WeaponType::None) {
		AddScore(SCORE_CRYSTAL_BONUS);
		Sound::PlayEffect(Sound::Se::Pickup);
		return;
	}
	AddScore(SCORE_ITEM_PICKUP);

	// 지금 든 무기와 같은 종류면 레벨 2
	PlayerPower& power = m_player.GetPower();
	if (power.weapon == weapon) {
		power.nWeaponLv = MAX_WEAPON_LV;
	}
	else {
		power.weapon = weapon;
		power.nWeaponLv = 1;
	}
}

void KnightmareGame::ApplyItem(const ItemType type) {
	Sound::PlayEffect(Sound::Se::Pickup);
	switch (type) {
	case ItemType::Points500:
		AddScore(SCORE_ITEM_500);
		break;
	case ItemType::Bomb:
		m_waves.KillAll(MakeWaveEnv());
		Sound::PlayEffect(Sound::Se::Bomb);
		break;
	case ItemType::Freeze:
		m_nFreezeTicks = FREEZE_TICKS;
		m_nFreezeClock = m_nSectionClock;
		Sound::StopBgm();
		break;
	case ItemType::Life:
		m_run.nLives = std::min(m_run.nLives + 1, 100);
		Sound::PlayEffect(Sound::Se::ExtraLife);
		break;
	default:
		break;
	}
}

void KnightmareGame::Draw(const Render::Point origin) const {
	const int nCamY = m_stage.GetCamY();

	if (m_nMountWait > 0) {
		Render::FillRect({ origin.x, origin.y, VIEW_W, VIEW_H }, COLOR_BG);
		TCHAR sz[16];
		_stprintf_s(sz, 16, _T("STAGE %02d"), m_nStageIdx);
		Sprites::DrawMsxText(origin.x + 12 * TILE_SIZE, origin.y + 9 * TILE_SIZE, sz);
		DrawHud(origin, m_nStageIdx);
		return;
	}

	m_stage.Draw(origin, m_tickCur);
	m_player.Draw(origin, nCamY, m_tickCur);
	m_waves.Draw(origin, MakeWaveEnv());
	if (m_boss)
		m_boss->Draw(origin, m_tickCur);
	if (m_crystal)
		m_crystal->Draw(origin, m_tickCur, m_player.GetPower().weapon);
	for (const PlayerShot& shot : m_vShot)
		shot.Draw(origin, nCamY, m_tickCur);

	DrawHud(origin, m_nStageIdx);
}

void KnightmareGame::DrawHud(const Render::Point origin, const int nStageShown, const int nLivesAdd) const {
	// 22~23행: SCORE/HISCORE/REST/STAGE 글자와 아래 줄에 숫자 수치
	static int s_texHud = 0;
	if (s_texHud == 0)
		s_texHud = Render::LoadTexture((Path::GetAssetDir() / Asset::Hud).c_str());

	const int y = origin.y + VIEW_H;
	// 필드에서 삐져나온 스프라이트를 덮는다
	const bool bFlash = m_boss && m_boss->IsBorderFlash();
	Render::FillRect({ origin.x, y, VIEW_W, HUD_H }, bFlash ? Render::Color{ 204, 204, 204, 255 } : COLOR_BG);
	Render::Sprite(s_texHud, { origin.x, y, VIEW_W, HUD_H }, { 0, 0, VIEW_W, HUD_H });

	auto drawNumber = [&](const int nCol, const int nDigits, const int nValue) {
		TCHAR sz[16];
		_stprintf_s(sz, 16, _T("%0*d"), nDigits, nValue);
		for (int nIdx = 0; nIdx < nDigits - 2 && sz[nIdx] == _T('0'); ++nIdx)
			sz[nIdx] = _T(' ');
		Sprites::DrawMsxText(origin.x + nCol * TILE_SIZE, y + TILE_SIZE, sz);
	};
	drawNumber(2, 6, std::min(m_run.nScore, MAX_SCORE));
	drawNumber(11, 6, std::min(std::max(Record::GetHiScore(), m_run.nScore), MAX_SCORE));
	drawNumber(21, 2, std::clamp(m_run.nLives - 1 + nLivesAdd, 0, 99));
	drawNumber(28, 2, nStageShown);

	// 백 크리스탈, 적 크리스탈
	{
		const PlayerPower& p = m_player.GetPower();
		const int nTicks = (p.nCrushTicks > 0) ? p.nCrushTicks : p.nTransparentTicks;
		if (nTicks > 0) {
			TCHAR sz[8];
			_stprintf_s(sz, 8, _T("%02d"), (nTicks + POWER_UNIT_TICKS - 1) / POWER_UNIT_TICKS);
			Sprites::DrawMsxText(origin.x + 4 * TILE_SIZE, origin.y + TILE_SIZE, sz);
		}
	}

	// 정지 아이템
	if (m_nFreezeTicks > 0) {
		TCHAR sz[16];
		_stprintf_s(sz, 16, _T("%02d %02d"), m_nFreezeTicks / 60, m_nFreezeTicks % 60);
		Sprites::DrawMsxText(origin.x + 24 * TILE_SIZE, origin.y + TILE_SIZE, sz);
	}

#ifdef _DEBUG
	if (g_bGodMode)
		Render::Text(origin.x + 2, origin.y + 2, _T("GOD"), COLOR_TEXT_WARN);
#endif
}
