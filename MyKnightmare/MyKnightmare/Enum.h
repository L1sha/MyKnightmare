#pragma once

// ---------------------------------------------------------------- 화면

constexpr int TILE_SIZE = 8;
constexpr int VIEW_COLS = 32;
constexpr int VIEW_ROWS = 22;                 // 플레이 필드. 아래 2행(16px)은 HUD
constexpr int VIEW_W = VIEW_COLS * TILE_SIZE; // 256
constexpr int VIEW_H = VIEW_ROWS * TILE_SIZE; // 176
constexpr int HUD_H = 16;

constexpr int GAME_LOGICAL_W = VIEW_W;         // 256
constexpr int GAME_LOGICAL_H = VIEW_H + HUD_H; // 192
constexpr int GAME_SCALE = 3;

constexpr int TPS = 60;

// ---------------------------------------------------------------- 스테이지 / 스크롤

constexpr int STRIP_ROWS = 244;              // 스테이지 지도 256x1952. 0행이 맨 위(보스)
constexpr int CAMERA_START_ROW = 220;        // 시작 때 화면 맨 위 행 = 220 - 걸음
constexpr int CAMERA_STOP_ROW = 4;           // 전진 횟수 = 216에서 스크롤 정지
constexpr int SCROLL_STEP_PX = 8;            // 64프레임마다 8px씩 한 번에 전진
constexpr int SCROLL_STEP_FRAMES = 64;
constexpr int SECTION_ROWS = 24;             // 구간(체크포인트 10개). 죽으면 현재 구간 처음부터
constexpr int BOSS_FLAG_STEP = 207;          // 전진 횟수이 이 값이 되면 보스 등장
constexpr int ENEMY_CLEAR_STEP = 202;        // 이후로는 잡몹이 모두 사라진다

constexpr int MAX_STAGE = 8;
constexpr int STARTING_LIVES = 3;
constexpr int EXTEND_SCORE = 100000;
constexpr int MAX_SCORE = 999999;

constexpr int DYING_TICKS = 144;

// ---------------------------------------------------------------- 플레이어

constexpr int PLAYER_START_X = 120;
constexpr int PLAYER_START_Y = 135;
constexpr int PLAYER_MIN_X = 3;
constexpr int PLAYER_MAX_X = 239;
constexpr int PLAYER_MIN_Y = 32;
constexpr int PLAYER_MAX_Y = 159;
constexpr int PLAYER_CRUSH_Y = 160;   // 스크롤에 밀려 이 아래로 가면 압사

constexpr int SPEED_LEVEL_COUNT = 5;          // 속도 0~4
constexpr int PLAYER_SPEED_Y[SPEED_LEVEL_COUNT] = { 14, 19, 23, 28, 32 };
constexpr int PLAYER_SPEED_X[SPEED_LEVEL_COUNT] = { 16, 21, 26, 30, 36 };
constexpr int FIRE_DRAW_TICKS = 6;            // 누르면 6프레임 동안 활을 당기고
constexpr int FIRE_RELEASE_TICK = 4;          // 그 4번째 프레임에 탄이 나간다
constexpr int AUTO_FIRE_TICKS = 8;            // 키다운 중 연사 간격
constexpr int SHIELD_MAX_HP = 30;
constexpr int TRANSPARENT_TICKS = 900;
constexpr int CRUSH_TICKS = 900;
constexpr int POWER_UNIT_TICKS = 20;
constexpr int FREEZE_TICKS = 601;
constexpr int MAX_WEAPON_LV = 2;

// ---------------------------------------------------------------- 점수

constexpr int SCORE_CRYSTAL_BONUS = 1000;
constexpr int SCORE_ITEM_PICKUP = 200;
constexpr int SCORE_ITEM_500 = 500;
constexpr int SCORE_FORMATION = 1000;
constexpr int SCORE_BOSS = 10000;

// ---------------------------------------------------------------- 지형

enum class TileType {
	None = -1,
	Begin = 0,
	Floor = Begin,
	Wall,
	Water,
	Bridge,
	End,
	Count = End,
};

// ---------------------------------------------------------------- 무기 / 아이템

enum class WeaponType {
	None = -1,
	Begin = 0,
	Arrow = Begin,
	TwinArrow,
	Fire,
	Boomerang,
	Sword,
	FireArrow,
	End,
	Count = End,
};

enum class PowerColor {
	None = -1,
	Begin = 0,
	Black = Begin,
	Blue,
	LightBlue,
	White,
	Red,
	End,
	Count = End,
};

enum class CrystalKind {
	None = -1,
	Begin = 0,
	Power = Begin,
	Weapon,
	End,
	Count = End,
};

enum class ItemType {
	None = -1,
	Begin = 0,
	Life = Begin,
	Points500,
	Bomb,
	Freeze,
	End,
	Count = End,
};

// ---------------------------------------------------------------- 입력

enum class Input {
	None = -1,
	Begin = 0,
	LeftDown = Begin,
	LeftUp,
	RightDown,
	RightUp,
	UpDown,
	UpUp,
	DownDown,
	DownUp,
	FireDown,
	FireUp,
	DebugGod,     // F2 무적 (Debug 빌드에서만 효과)
	DebugBoss,    // F3 보스 직행
	DebugWeapon,  // F4 무기 순환
	DebugClear,   // F5 스테이지 클리어
	DebugPower,   // F6 속도+실드
	PauseIn,      // 일시정지에 들어감
	PauseOut,     // 일시정지에서 나옴: 60프레임 동안 게임이 멈춰 있다
	End,
	Count = End,
};

// ---------------------------------------------------------------- 색 (MSX1 TMS9918A 팔레트 기반)

inline constexpr Render::Color COLOR_BG = { 0, 0, 0 };
inline constexpr Render::Color COLOR_TEXT = { 255, 255, 255 };
inline constexpr Render::Color COLOR_TEXT_DIM = { 128, 118, 241 };
inline constexpr Render::Color COLOR_TEXT_HI = { 222, 208, 135 };
inline constexpr Render::Color COLOR_TEXT_WARN = { 219, 101, 89 };
inline constexpr Render::Color COLOR_WHITE = { 255, 255, 255, 255 };

// ---------------------------------------------------------------- 소리
namespace Sound {

	enum class Se : int {
		BatFlapB = 0x02,         // 박쥐 날갯짓
		ArrowShot = 0x03,        // 화살·이중 화살 발사
		BoomerangShot = 0x05,    // 부메랑 발사
		FireShot = 0x06,         // 불·불화살 발사
		SorcererB = 0x08,        // 소서러 B가 움직임
		BoneRevive = 0x09,       // 본이 다시 일어남
		EnemyCrack = 0x0A,       // 좀비가 갈라짐 / 본이 맞아 무너짐
		BossHit = 0x0B,          // 보스가 맞음
		BossDeflect = 0x0C,      // 보스가 탄을 튕김
		CrystalHit = 0x0E,       // 떠다니는 아이템을 맞힘
		BlockHit = 0x0F,         // 오브젝트를 한 발 맞힘
		BlockBroken = 0x10,      // 오브젝트를 다 맞힘
		ShieldBlock = 0x11,      // 실드가 탄을 막음
		Pickup = 0x12,           // 두루마리·값 없는 아이템을 먹음
		PowerWarn = 0x13,        // 투명·박치기가 곧 끝남
		PowerEnd = 0x14,         // 투명·박치기가 끝남
		ExtraLife = 0x15,        // 1UP
		BossDefeat = 0x17,       // 보스 격파 시작
		FreezeHurry = 0x19,      // 정지 시계
		BatFlapA = 0x41,         // 박쥐 날갯짓
		SwordShot = 0x44,        // 검 발사
		BossRay = 0x47,          // 5스테이지 보스 광선
		EnemyDown = 0x4D,        // 잡몹 격파, 구름 돌진, 탄 떨어뜨림, 문 부서짐
		Bomb = 0x56,             // 폭탄
		BossTongue = 0x5A,       // 6스테이지 보스 혀
		Pause = 0xA8,            // 일시정지 들어감·나옴
	};

	namespace Music {
		inline constexpr const TCHAR* GameStart = _T("musica_B7");    // 카운트다운, 보스 격파 뒤 퇴장
		inline constexpr const TCHAR* BossFanfare = _T("musica_6B");  // 보스 격파 팡파레
		inline constexpr const TCHAR* Death = _T("musica_AE");        // 플레이어 사망
		inline constexpr const TCHAR* ItemJingle = _T("musica_A5");   // 아이템 획득
		inline constexpr const TCHAR* SecretExit = _T("musica_B1");   // 비밀 출구
		inline constexpr const TCHAR* GameOver = _T("musica_BA");     // GAME OVER
		inline constexpr const TCHAR* Ending = _T("musica_B4");       // 엔딩 글자
		inline constexpr const TCHAR* Fallback = _T("musica_A3");     // 곡 파일이 없을 때
	}

}

// ---------------------------------------------------------------- 그림
namespace Spr {

	inline constexpr const char* Boss1Frame0 = "boss1_0";  // 1스테이지 메두사
	inline constexpr const char* Boss1Frame1 = "boss1_1";
	inline constexpr const char* Boss2Prefix = "boss2_";  // 2스테이지 데스
	inline constexpr const char* Boss2Shadow = "boss2_shadow";  // 2스테이지 그림자
	inline constexpr const char* Boss3Prefix = "boss3_";  // 3스테이지 사탄
	inline constexpr const char* Boss3Shadow = "boss3_shadow";
	inline constexpr const char* Boss4Prefix = "boss4_";  // 4스테이지 엘더
	inline constexpr const char* Boss4Piece0 = "boss4_piece_0";  // 4스테이지 도화선 탄
	inline constexpr const char* Boss4Piece1 = "boss4_piece_1";
	inline constexpr const char* Boss4Shadow = "boss4_shadow";
	inline constexpr const char* Boss5Frame0 = "boss5_0";  // 5스테이지 소드맨
	inline constexpr const char* Boss5Frame1 = "boss5_1";
	inline constexpr const char* Boss5Flash = "boss5_flash";  // 5스테이지 광선
	inline constexpr const char* Boss6Frame0 = "boss6_0";  // 6스테이지 자이언트
	inline constexpr const char* Boss6Frame1 = "boss6_1";
	inline constexpr const char* Boss7APrefix = "boss7_a_";  // 7스테이지 기사
	inline constexpr const char* Boss7BPrefix = "boss7_b_";
	inline constexpr const char* Boss8Frame0 = "boss8_0";  // 8스테이지 휘드노스
	inline constexpr const char* Boss8Frame1 = "boss8_1";
	inline constexpr const char* CrystalPrefix = "crystal_";  // 떠다니는 아이템
	inline constexpr const char* Eshot98Boss = "eshot_98_boss";  // 타일 보스 가시 탄
	inline constexpr const char* EshotBonePrefix = "eshot_bone_";  // 뼈
	inline constexpr const char* FxBurstPrefix = "fx_burst_";  // 떨어진 뼈
	inline constexpr const char* FxEnemyFlamePrefix = "fx_enemy_flame_";  // 잡몹 죽음
	inline constexpr const char* FxFlame44Yellow = "fx_flame_44_yellow";  // 격파 불꽃 앞 (머리)
	inline constexpr const char* FxFlame48Darkred = "fx_flame_48_darkred";  // 격파 불꽃 뒤
	inline constexpr const char* FxFlame4CYellow = "fx_flame_4C_yellow";  // 격파 불꽃 앞 (몸통)
	inline constexpr const char* FxFlame50Darkred = "fx_flame_50_darkred";
	inline constexpr const char* FxFlame54Darkred = "fx_flame_54_darkred";  // 격파 불꽃 꼬리
	inline constexpr const char* PlayerAnim1Prefix = "player_anim1_";  // 실드
	inline constexpr const char* PlayerAnim2Prefix = "player_anim2_";  // 투명
	inline constexpr const char* PlayerDeathPrefix = "player_death_";  // 죽음
	inline constexpr const char* PlayerWalkPrefix = "player_walk_";  // 포포론 걷기
	inline constexpr const char* Popup1000 = "popup_1000";  // 편대 1000점
	inline constexpr const char* ShotArrow = "shot_arrow";  // 화살
	inline constexpr const char* ShotBoomerang = "shot_boomerang";  // 부메랑
	inline constexpr const char* ShotDoubleArrow = "shot_double_arrow";  // 이중 화살
	inline constexpr const char* ShotDoubleSword = "shot_double_sword";  // 이중 검
	inline constexpr const char* ShotFire = "shot_fire";  // 불
	inline constexpr const char* ShotFireArrow = "shot_fire_arrow";  // 불화살
	inline constexpr const char* ShotSword = "shot_sword";  // 검
	inline constexpr const char* TileBlockTaken = "tile_block_taken";  // 먹은 자리 흰 블록
	inline constexpr const char* TileExit = "tile_exit";  // EXIT 표지판
	inline constexpr const char* TileGreyBlock = "tile_grey_block";  // 회색 블록
	inline constexpr const char* TileQblock = "tile_qblock";  // ? 블록
	inline constexpr const char* TileScroll500 = "tile_scroll_500";  // 500점 두루마리
	inline constexpr const char* TileScrollBomb = "tile_scroll_bomb";  // 폭탄 두루마리
	inline constexpr const char* TileScrollFreeze = "tile_scroll_freeze";  // 정지 두루마리
	inline constexpr const char* TileScrollLife = "tile_scroll_life";  // 1UP 두루마리

}

namespace Asset {

	inline constexpr const TCHAR* Sprites = _T("sprites.png");  // 스프라이트 아틀라스
	inline constexpr const TCHAR* Font = _T("font_msx.png");  // MSX 글꼴
	inline constexpr const TCHAR* Hud = _T("hud.png");  // 아래 HUD 바탕
	inline constexpr const TCHAR* Bridge = _T("bridge.png");  // 숨은 다리 4x4
	inline constexpr const TCHAR* TitleLogo = _T("title_logo.png");  // 타이틀 로고
	inline constexpr const TCHAR* EndingPrincess = _T("ending_princess.png");  // 엔딩 아프로디테

}
