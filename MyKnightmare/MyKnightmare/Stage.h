#pragma once

#include "StageData.h"
#include "Pixel.h"

// 배경은 stageN.png를 그대로 그리고, 그 위에 맵의 변경 상태를 반영(?블록/회색블록/다리/EXIT)
class Stage {
public:
	Stage(const StageData& data, const bool bExitEnabled);

	void Update(const bool bStepNow);
	void Draw(const Render::Point origin, const uint64_t tickCur) const;

	void ResetToSection();  // 죽으면 체크포인트
	void JumpToBoss();

	const StageData& GetData() const { return m_data; }
	int GetCamY() const { return Pixel::FromPixel(GetCamTopPx()); }
	int GetCamTopPx() const { return (CAMERA_START_ROW - m_nStep) * TILE_SIZE; }
	int GetScrollDelta() const { return m_nScrollDelta; }
	int GetStep() const { return m_nStep; }
	int GetSection() const { return m_nStep / SECTION_ROWS; }
	bool IsAtTop() const { return m_nStep >= CAMERA_START_ROW - CAMERA_STOP_ROW; }

	bool IsBlockedPx(const int nX, const int nY) const;
	bool IsOnScreen(const int nY, const int nMarginPx) const;

	enum class ShotHit {
		None = -1,
		Damaged = 0,
		Broken,
	};
	ShotHit HitObjectAt(const Render::Rect& rcShot, Render::Point* pCenter);
	ItemType PickupAt(const Render::Rect& rcBody, Render::Point* pCenter);
	int TouchExitAt(const Render::Rect& rcBody) const;
	int FindPassage(const Render::Rect& rcBody) const;


private:
	enum class ObjState {
		Hidden,   // 숨은 블록
		Shown,    // ‘?’ 블록
		Broken,   // 종류 확정된 블록
		Taken,    // 아이템 먹고 남은 자리
	};

	struct ObjRuntime {
		ObjState state = ObjState::Hidden;
		int nHitsLeft = 0;
	};

	void RestoreObjects();
	void RebuildBridgeMask();
	bool IsSolidObjectAt(const int nCol, const int nRow) const;
	Render::Rect ObjectRectSub(const StageObject& obj) const;
	Render::Rect ObjectBoxSub(const StageObject& obj) const;
	bool AreObjectsActive() const { return !IsAtTop(); }
	static Render::Rect BridgeTiles(const StageObject& obj);

	StageData m_data;
	bool m_bExitEnabled = false;
	std::vector<ObjRuntime> m_vObj;
	std::vector<uint8_t> m_vBridge; // 다리가 놓인 칸 (물이어도 지나갈 수 있다)

	int m_nStep = 0;
	int m_nScrollDelta = 0;
};
