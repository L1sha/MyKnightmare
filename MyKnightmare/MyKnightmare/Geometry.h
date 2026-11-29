#pragma once

#include "Pixel.h"

namespace Geometry {

	inline bool Overlap(const Render::Rect& a, const Render::Rect& b) {
		return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
	}

	inline Render::Rect CenterRect(const int nX, const int nY, const int nPxW, const int nPxH) {
		const int nW = Pixel::FromPixel(nPxW);
		const int nH = Pixel::FromPixel(nPxH);
		return { nX - nW / 2, nY - nH / 2, nW, nH };
	}

}
