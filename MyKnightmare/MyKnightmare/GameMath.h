#pragma once

#include "GameTables.h"

namespace GameMath {

	enum AngleQuadrant {
		FirstQuadrant = 0,
		SecondQuadrant,
		ThirdQuadrant,
		FourthQuadrant,
	};

	enum AimQuadrant {
		AboveRight = 0,
		AboveLeft,
		BelowLeft,
		BelowRight,
	};

	inline void SinCos(const int nAngle, int& nVY, int& nVX, int& nVY128) {
		const int nWrapped = nAngle & 0xFF;
		int nQuadrant = FirstQuadrant;
		int nFold = 0;
		if (nWrapped < 65) {
			nQuadrant = FirstQuadrant;
			nFold = nWrapped;
		}
		else if (nWrapped < 128) {
			nQuadrant = SecondQuadrant;
			nFold = 128 - nWrapped;
		}
		else if (nWrapped < 192) {
			nQuadrant = ThirdQuadrant;
			nFold = nWrapped - 128;
		}
		else {
			nQuadrant = FourthQuadrant;
			nFold = (-nWrapped) & 0xFF;
		}
		nVX = Table::COS255[nFold];
		if (nQuadrant == SecondQuadrant || nQuadrant == ThirdQuadrant)
			nVX = -nVX;
		nVY = Table::COS255[64 - nFold];
		if (nQuadrant < ThirdQuadrant)
			nVY = -nVY;
		nVY128 = Table::COS128[64 - nFold];
	}

	inline int AngleTo(const int nFromY, const int nFromX, const int nToY, const int nToX) {
		const int nTargetY = (nToY + 8) & 0xFF;
		const int nTargetX = (nToX + 8) & 0xFF;
		int bBelow = 1;
		int nAbsDY = 0;
		const int nDY = (nTargetY - nFromY) & 0xFF;
		if (nDY != 0) {
			nAbsDY = nDY;
			if (nTargetY < nFromY) {
				bBelow = 0;
				nAbsDY = (-nDY) & 0xFF;
			}
		}
		int bLeft = 0;
		int nAbsDX = 0;
		const int nDX = (nTargetX - nFromX) & 0xFF;
		if (nDX != 0) {
			nAbsDX = nDX;
			if (nTargetX < nFromX) {
				bLeft = 1;
				nAbsDX = (-nDX) & 0xFF;
			}
		}
		int nQuadrant = bBelow + bLeft;
		if (nQuadrant == AboveLeft && bBelow == 1)
			nQuadrant = BelowRight;
		const int nRatio = (nAbsDX == 0) ? 65535 : std::min((nAbsDY << 8) / nAbsDX, 65535);
		int nOffset = 64;
		for (const uint16_t nTan : Table::TAN) {
			if (nTan < nRatio)
				break;
			nOffset -= 8;
			if (nOffset == 0)
				break;
		}
		switch (nQuadrant) {
		case AboveLeft:
			return (128 - nOffset) & 0xFF;
		case BelowLeft:
			return (128 + nOffset) & 0xFF;
		case BelowRight:
			return (-nOffset) & 0xFF;
		default:
			return nOffset;
		}
	}

}
