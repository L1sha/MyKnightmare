#pragma once

class KnightmareGame;

class Ending {
public:
	void Start(const int nWaitFrames);
	bool Update();
	void Draw(const KnightmareGame& game) const;

private:
	enum Phase {
		WaitSound = 0,
		Caption,
		PrincessDescends,
		PlayerAscends,
		Meet,
		Shrink,
		Farewell,
	};

	int m_nPhase = WaitSound;
	int m_nWait = 0;
	uint64_t m_nFrame = 0;
	int m_nPrincessY = 0;
	int m_nPlayerY = 0;
	int m_nClock = 0;
	int m_nLeft = 0;
	int m_nTop = 0;
	int m_nWidth = 32;
	int m_nHeight = 22;
};
