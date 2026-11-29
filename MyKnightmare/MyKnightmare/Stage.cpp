#include "stdafx.h"
#include "Stage.h"
#include "Sprites.h"
#include "Paths.h"
#include "Geometry.h"

namespace {

	const char* ItemTileName(const ItemType item) {
		switch (item) {
		case ItemType::Life:
			return Spr::TileScrollLife;
		case ItemType::Bomb:
			return Spr::TileScrollBomb;
		case ItemType::Freeze:
			return Spr::TileScrollFreeze;
		default:
			return Spr::TileScroll500;
		}
	}

	Render::Rect InclusiveBody(const Render::Rect& rcBody) { return { rcBody.x, rcBody.y, rcBody.w + Pixel::FromPixel(1), rcBody.h + Pixel::FromPixel(1) };
	}

}

Stage::Stage(const StageData& data, const bool bExitEnabled) : m_data(data), m_bExitEnabled(bExitEnabled) {
	RestoreObjects();
}

void Stage::RestoreObjects() {
	m_vObj.assign(m_data.m_vObject.size(), ObjRuntime{});
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		ObjRuntime& rt = m_vObj[nIdx];
		rt.nHitsLeft = obj.nHits;
		switch (obj.kind) {
		case StageObject::Kind::Exit:
			rt.state = ObjState::Hidden;
			break;
		case StageObject::Kind::Passage:
			rt.state = ObjState::Shown;
			break;
		default:
			rt.state = obj.bHidden ? ObjState::Hidden : ObjState::Shown;
			break;
		}
	}
	RebuildBridgeMask();
}

Render::Rect Stage::BridgeTiles(const StageObject& obj) {
	return { obj.nCol - 1, obj.nRow - 2, 4, 4 };
}

void Stage::RebuildBridgeMask() {
	m_vBridge.assign(STRIP_ROWS * VIEW_COLS, 0);
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		if (obj.kind != StageObject::Kind::Bridge || m_vObj[nIdx].state != ObjState::Broken)
			continue;
		const Render::Rect rc = BridgeTiles(obj);
		for (int nRow = rc.y; nRow < rc.y + rc.h; ++nRow) {
			for (int nCol = rc.x; nCol < rc.x + rc.w; ++nCol) {
				if (nCol >= 0 && nCol < VIEW_COLS && nRow >= 0 && nRow < STRIP_ROWS)
					m_vBridge[nRow * VIEW_COLS + nCol] = 1;
			}
		}
	}
}

void Stage::Update(const bool bStepNow) {
	m_nScrollDelta = 0;
	if (!bStepNow || IsAtTop())
		return;

	// bStepNow일 때 한 스텝 전진
	++m_nStep;
	m_nScrollDelta = Pixel::FromPixel(SCROLL_STEP_PX);
}

void Stage::ResetToSection() {
	// 체크포인트로 이동
	m_nStep = GetSection() * SECTION_ROWS;
	m_nScrollDelta = 0;
	RestoreObjects();
}

void Stage::JumpToBoss() {
	m_nStep = CAMERA_START_ROW - CAMERA_STOP_ROW;
	m_nScrollDelta = 0;
}

bool Stage::IsSolidObjectAt(const int nCol, const int nRow) const {
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		if (obj.kind != StageObject::Kind::Grey || m_vObj[nIdx].state != ObjState::Broken)
			continue;
		if (nCol >= obj.nCol && nCol < obj.nCol + 2 && nRow >= obj.nRow && nRow < obj.nRow + 2)
			return true;
	}
	return false;
}

bool Stage::IsBlockedPx(const int nX, const int nY) const {
	const int nCol = Pixel::FloorDiv(nX, TILE_SIZE);
	const int nRow = Pixel::FloorDiv(nY, TILE_SIZE);
	if (nCol < 0 || nCol >= VIEW_COLS || nRow < 0 || nRow >= STRIP_ROWS)
		return false;

	switch (m_data.GetTile(nCol, nRow)) {
	case TileType::Wall:
		return true;
	case TileType::Water:
		if (!m_vBridge[nRow * VIEW_COLS + nCol])
			return true;
		break;
	default:
		break;
	}
	return IsSolidObjectAt(nCol, nRow);
}

bool Stage::IsOnScreen(const int nY, const int nMarginPx) const {
	const int nMargin = Pixel::FromPixel(nMarginPx);
	return nY >= GetCamY() - nMargin && nY < GetCamY() + Pixel::FromPixel(VIEW_H) + nMargin;
}

Render::Rect Stage::ObjectRectSub(const StageObject& obj) const {
	return { Pixel::FromTile(obj.nCol), Pixel::FromTile(obj.nRow), Pixel::FromPixel(16), Pixel::FromPixel(16) };
}

Render::Rect Stage::ObjectBoxSub(const StageObject& obj) const {
	return { Pixel::FromPixel(obj.nX), Pixel::FromTile(obj.nRow), Pixel::FromPixel(9), Pixel::FromPixel(9) };
}

Stage::ShotHit Stage::HitObjectAt(const Render::Rect& rcShot, Render::Point* pCenter) {
	if (!AreObjectsActive())
		return ShotHit::None;
	const int nOne = Pixel::FromPixel(1);
	const Render::Rect rcHit = { rcShot.x, rcShot.y, rcShot.w + nOne, rcShot.h + nOne };
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		ObjRuntime& rt = m_vObj[nIdx];
		if (obj.kind == StageObject::Kind::Passage || (obj.kind == StageObject::Kind::Exit && !m_bExitEnabled))
			continue;
		if (rt.state != ObjState::Hidden && rt.state != ObjState::Shown)
			continue;

		const Render::Rect rc = ObjectRectSub(obj);
		if (!Geometry::Overlap(ObjectBoxSub(obj), rcHit) || !IsOnScreen(rc.y, 0))
			continue;

		*pCenter = { rc.x + rc.w / 2, rc.y + rc.h / 2 };
		// 숨어 있던 것은 처음 맞으면 ‘?’로 보인다
		rt.state = ObjState::Shown;
		if (--rt.nHitsLeft > 0)
			return ShotHit::Damaged;
		rt.state = ObjState::Broken;
		if (obj.kind == StageObject::Kind::Bridge)
			RebuildBridgeMask();
		return ShotHit::Broken;
	}
	return ShotHit::None;
}

ItemType Stage::PickupAt(const Render::Rect& rcBody, Render::Point* pCenter) {
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		if (!AreObjectsActive() || obj.kind != StageObject::Kind::Block || m_vObj[nIdx].state != ObjState::Broken)
			continue;
		const Render::Rect rc = ObjectRectSub(obj);
		if (!Geometry::Overlap(ObjectBoxSub(obj), InclusiveBody(rcBody)))
			continue;
		m_vObj[nIdx].state = ObjState::Taken;
		*pCenter = { rc.x + rc.w / 2, rc.y + rc.h / 2 };
		return obj.item;
	}
	return ItemType::None;
}

int Stage::TouchExitAt(const Render::Rect& rcBody) const {
	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		if (AreObjectsActive() && obj.kind == StageObject::Kind::Exit && m_vObj[nIdx].state == ObjState::Broken && Geometry::Overlap(ObjectBoxSub(obj), InclusiveBody(rcBody)))
			return obj.nExtra;
	}
	return 0;
}

int Stage::FindPassage(const Render::Rect& rcBody) const {
	if (!AreObjectsActive())
		return 0;
	for (const StageObject& obj : m_data.m_vObject) {
		if (obj.kind != StageObject::Kind::Passage)
			continue;
		const Render::Rect rc = { Pixel::FromPixel(obj.nX), Pixel::FromTile(obj.nRow), Pixel::FromPixel(9), Pixel::FromPixel(obj.nHeight + 1) };
		if (Geometry::Overlap(rc, InclusiveBody(rcBody)))
			return obj.nExtra;
	}
	return 0;
}

void Stage::Draw(const Render::Point origin, const uint64_t tickCur) const {
	const int nTop = GetCamTopPx();
	Render::Sprite(Sprites::GetStageTexture(m_data.m_nStage), { origin.x, origin.y, VIEW_W, VIEW_H }, { 0, nTop, VIEW_W, VIEW_H });

	for (size_t nIdx = 0; nIdx < m_vObj.size(); ++nIdx) {
		const StageObject& obj = m_data.m_vObject[nIdx];
		const ObjState state = m_vObj[nIdx].state;
		const int x = origin.x + obj.nCol * TILE_SIZE;
		const int y = origin.y + obj.nRow * TILE_SIZE - nTop;
		if (y < origin.y - 32 || y > origin.y + VIEW_H)
			continue;

		if (obj.kind == StageObject::Kind::Passage)
			continue;
		if (state == ObjState::Shown) {
			Sprites::Draw(Spr::TileQblock, x, y);
			continue;
		}
		switch (obj.kind) {
		case StageObject::Kind::Block:
			if (state == ObjState::Broken)
				Sprites::Draw(ItemTileName(obj.item), x, y);
			else if (state == ObjState::Taken)
				Sprites::Draw(Spr::TileBlockTaken, x, y);
			break;
		case StageObject::Kind::Grey:
			if (state == ObjState::Broken)
				Sprites::Draw(Spr::TileGreyBlock, x, y);
			break;
		case StageObject::Kind::Exit:
			if (state == ObjState::Broken)
				Sprites::Draw(Spr::TileExit, x, y);
			break;
		case StageObject::Kind::Bridge:
			if (state == ObjState::Broken) {
				const Render::Rect rc = BridgeTiles(obj);
				Render::Sprite(Sprites::GetBridgeTexture(), { origin.x + rc.x * TILE_SIZE, origin.y + rc.y * TILE_SIZE - nTop, 32, 32 }, { 0, 0, 32, 32 });
			}
			break;
		default:
			break;
		}
	}

	(void)tickCur;
}
