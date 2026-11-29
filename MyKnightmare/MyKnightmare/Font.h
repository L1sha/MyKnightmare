#pragma once

namespace Font {

	constexpr int TEX_W = 205;
	constexpr int TEX_H = 28;

	int GetPixelHeight(const Render::FontSize font);
	const Render::Rect* FindGlyph(const wchar_t ch);
	int GetAdvance(const wchar_t ch);

}
