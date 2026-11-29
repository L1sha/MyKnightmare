#pragma once

#include "KnightmareGame.h"

namespace Replay {

	struct StageRecord {
		int nStageIdx = 1;
		bool bExitEnabled = false;
		RunState start;
		RunState end;
		uint64_t nTicks = 0;
		bool bCleared = false;
		int nWarpStage = 0;
		std::list<TickInput> lInput;
	};

	struct Run {
		bool bGodMode = false;
		std::vector<StageRecord> vStage;
	};

	fs::path GetDir();
	bool Save(const Run& run, fs::path* pOut = nullptr);
	bool Load(const fs::path& path, Run& run);
	std::vector<fs::path> List();

	bool SameState(const RunState& a, const RunState& b);
	std::string Describe(const RunState& s);

}
