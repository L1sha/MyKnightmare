#include "stdafx.h"
#include "UI.h"

namespace UI {

	namespace {

		int ScaleComp() {
			return std::max(1, GAME_SCALE / Render::GetScale());
		}

		Render::FontSize BumpFont(const Render::FontSize font, const int nSteps) {
			const int nMax = static_cast<int>(Render::FontSize::Count) - 1;
			return static_cast<Render::FontSize>(std::min(nMax, static_cast<int>(font) + nSteps));
		}

	}

	void MenuBox(const tstring& sTitle, const std::vector<tstring>& vItems, const int nCursor, const bool bOverlay, const std::vector<tstring>& vInfoLines) {
		const Render::Rect rcClient = Render::LogicalRect();
		const int nComp = ScaleComp();
		const Render::FontSize titleFont = BumpFont(Render::FontSize::Small, nComp - 1);
		const Render::FontSize bodyFont = BumpFont(Render::FontSize::Tiny, nComp - 1);

		const int nBoxWidth = std::min((bOverlay ? 160 : 220) * nComp, rcClient.w - 16);
		const int nInfoHeight = 10 * nComp;
		const int nLineHeight = 14 * nComp;
		const int nPad = 6 * nComp;
		const int nBoxHeight = nPad + 16 * nComp + vInfoLines.size() * nInfoHeight + 8 * nComp + vItems.size() * nLineHeight + nPad;
		const int x = (rcClient.w - nBoxWidth) / 2;
		int y = (rcClient.h - nBoxHeight) / 2;

		Render::FillRect({ x, y, nBoxWidth, nBoxHeight }, COLOR_BG);
		Render::FrameRect({ x, y, nBoxWidth, nBoxHeight }, 1, COLOR_TEXT);

		y += nPad;
		Render::Text(x + 10 * nComp, y, sTitle, COLOR_TEXT, titleFont);
		y += 16 * nComp;

		for (const tstring& sInfo : vInfoLines) {
			Render::Text(x + 10 * nComp, y, sInfo, COLOR_TEXT, bodyFont);
			y += nInfoHeight;
		}
		y += 8 * nComp;

		int nIdx = 0;
		for (const tstring& sItem : vItems) {
			const bool bSelected = (nIdx == nCursor);
			Render::Text(x + 14 * nComp, y, (bSelected ? _T("- ") : _T("  ")) + sItem, COLOR_TEXT, bodyFont);
			y += nLineHeight;
			++nIdx;
		}
	}

}
