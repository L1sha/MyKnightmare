#include "stdafx.h"
#include "Font.h"

namespace Font {

	namespace {

		constexpr int HEIGHT[static_cast<int>(Render::FontSize::Count)] = { 8, 16, 16, 24 }; // 8의 배수로 맞춰야 도트가 고르게 확대된다
		constexpr int SPACE_ADVANCE = 4;

		struct Glyph {
			wchar_t ch;
			Render::Rect rc;
		};
		constexpr Glyph GLYPHS[] = {
			{ L'0', {2, 1, 7, 8} },   { L'1', {12, 1, 6, 8} },  { L'2', {20, 1, 7, 8} },  { L'3', {29, 1, 7, 8} },
			{ L'4', {38, 1, 7, 8} },  { L'5', {47, 1, 7, 8} },  { L'6', {56, 1, 7, 8} },  { L'7', {65, 1, 7, 8} },
			{ L'8', {74, 1, 7, 8} },  { L'9', {83, 1, 7, 8} },  { L'.', {92, 1, 1, 8} },  { L'~', {101, 1, 6, 8} },
			{ L'\x266A', {110, 1, 7, 8} }, { L'\x00A9', {118, 1, 8, 8} },
			{ L'A', {128, 1, 7, 8} }, { L'B', {137, 1, 7, 8} }, { L'C', {146, 1, 7, 8} }, { L'D', {155, 1, 7, 8} },
			{ L'E', {165, 1, 6, 8} }, { L'F', {174, 1, 6, 8} },
			{ L'G', {2, 10, 7, 8} },   { L'H', {11, 10, 7, 8} },  { L'I', {20, 10, 6, 8} },  { L'J', {29, 10, 7, 8} },
			{ L'K', {38, 10, 7, 8} },  { L'L', {47, 10, 7, 8} },  { L'M', {56, 10, 7, 8} },  { L'N', {65, 10, 7, 8} },
			{ L'O', {74, 10, 7, 8} },  { L'P', {83, 10, 7, 8} },  { L'Q', {92, 10, 7, 8} },  { L'R', {101, 10, 7, 8} },
			{ L'S', {110, 10, 7, 8} }, { L'T', {119, 10, 6, 8} }, { L'U', {128, 10, 7, 8} }, { L'V', {137, 10, 7, 8} },
			{ L'W', {146, 10, 7, 8} }, { L'X', {155, 10, 7, 8} }, { L'Y', {164, 10, 6, 8} }, { L'Z', {173, 10, 7, 8} },
			{ L'-', {183, 10, 5, 8} },
			// 아래는 Font.png에 추가로 그려 둔 글리프 (메뉴/일시정지 글자용)
			{ L'!', {0, 20, 2, 8} },    { L'?', {4, 20, 7, 8} },    { L':', {13, 20, 2, 8} },   { L'/', {17, 20, 7, 8} },
			{ L'+', {26, 20, 7, 8} },
		};

	}

	int GetPixelHeight(const Render::FontSize font) {
		return HEIGHT[static_cast<int>(font)];
	}

	const Render::Rect* FindGlyph(const wchar_t ch) {
		for (const Glyph& g : GLYPHS) {
			if (g.ch == ch)
				return &g.rc;
		}
		return nullptr;
	}

	int GetAdvance(const wchar_t ch) {
		if (ch == L' ')
			return SPACE_ADVANCE;
		const Render::Rect* pRc = FindGlyph(ch);
		return pRc ? pRc->w + 1 : SPACE_ADVANCE;
	}

}
