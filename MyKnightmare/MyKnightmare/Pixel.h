#pragma once

namespace Pixel {

	constexpr int SUB = 16;
	constexpr int TILE_SUB = TILE_SIZE * SUB;

	constexpr int ToPixel(const int nSub) { return nSub >= 0 ? (nSub >> 4) : -((-nSub + SUB - 1) >> 4); }
	constexpr int FromPixel(const int nPixel) { return nPixel * SUB; }
	constexpr int FromTile(const int nTile) { return nTile * TILE_SUB; }

	constexpr int FloorDiv(const int nValue, const int nDiv) {
		const int nQuot = nValue / nDiv;
		return (nValue % nDiv != 0 && ((nValue < 0) != (nDiv < 0))) ? nQuot - 1 : nQuot;
	}

}
