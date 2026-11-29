#include "stdafx.h"
#include "Record.h"
#include "Paths.h"

namespace Record {

	namespace {

		constexpr int DEFAULT_HI_SCORE = 0;

		int g_nHiScore = DEFAULT_HI_SCORE;
		int g_nReachedStage = 1;

		fs::path FilePath() {
			return Path::GetExeDir() / _T("record.txt");
		}

	}

	void Load() {
		std::ifstream in(FilePath());
		std::string sKey;
		int nValue = 0;
		while (in >> sKey >> nValue) {
			if (sKey == "hiscore")
				g_nHiScore = std::clamp(nValue, 0, MAX_SCORE);
			else if (sKey == "reached")
				g_nReachedStage = std::clamp(nValue, 1, MAX_STAGE);
		}
	}

	void Save() {
		std::ofstream out(FilePath());
		out << "hiscore " << g_nHiScore << '\n' << "reached " << g_nReachedStage << '\n';
	}

	void Reset() {
		g_nHiScore = DEFAULT_HI_SCORE;
		g_nReachedStage = 1;
		Save();
	}

	int GetHiScore() {
		return g_nHiScore;
	}

	void SubmitScore(const int nScore) {
		g_nHiScore = std::max(g_nHiScore, nScore);
	}

	int GetReachedStage() {
		return g_nReachedStage;
	}

	void ReachStage(const int nStageIdx) {
		g_nReachedStage = std::clamp(std::max(g_nReachedStage, nStageIdx), 1, MAX_STAGE);
	}

}
