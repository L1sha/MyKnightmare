#include "stdafx.h"
#include "Replay.h"
#include "Paths.h"

namespace Replay {

	namespace {

		constexpr const char* MAGIC = "knightmare-replay";
		constexpr int VERSION = 1;

		void WriteState(std::ostream& out, const RunState& s) {
			const PlayerPower& p = s.power;
			out << s.nScore << ' ' << s.nLives << ' ' << s.nNextExtend << ' ' << static_cast<int>(p.weapon) << ' ' << p.nWeaponLv << ' '
				<< p.nSpeedLv << ' ' << p.nShieldHP << ' ' << p.nTransparentTicks << ' ' << p.nCrushTicks;
		}

		bool ReadState(std::istream& in, RunState& s) {
			int nWeapon = 0;
			PlayerPower& p = s.power;
			in >> s.nScore >> s.nLives >> s.nNextExtend >> nWeapon >> p.nWeaponLv >> p.nSpeedLv >> p.nShieldHP >> p.nTransparentTicks >> p.nCrushTicks;
			p.weapon = static_cast<WeaponType>(nWeapon);
			return static_cast<bool>(in);
		}

	}

	fs::path GetDir() {
		return Path::GetExeDir() / _T("replay");
	}

	bool Save(const Run& run, fs::path* pOut) {
		if (run.vStage.empty())
			return false;
		std::error_code ec;
		fs::create_directories(GetDir(), ec);

		const time_t tRaw = time(nullptr);
		tm stTime{};
		localtime_s(&stTime, &tRaw);
		TCHAR sName[64];
		_stprintf_s(sName, 64, _T("%02d%02d%02d_%02d%02d%02d.txt"), stTime.tm_year % 100, stTime.tm_mon + 1, stTime.tm_mday,
			stTime.tm_hour, stTime.tm_min, stTime.tm_sec);
		const fs::path path = GetDir() / sName;

		std::ofstream out(path);
		if (!out)
			return false;
		out << MAGIC << ' ' << VERSION << '\n';
		out << "god " << (run.bGodMode ? 1 : 0) << '\n';
		for (const StageRecord& rec : run.vStage) {
			out << "stage " << rec.nStageIdx << " exit " << (rec.bExitEnabled ? 1 : 0) << " start ";
			WriteState(out, rec.start);
			out << " end ";
			WriteState(out, rec.end);
			out << " ticks " << rec.nTicks << " cleared " << (rec.bCleared ? 1 : 0) << " warp " << rec.nWarpStage << '\n';
			for (const TickInput& ti : rec.lInput)
				out << ti.tick << ' ' << static_cast<int>(ti.input) << '\n';
		}
		if (pOut)
			*pOut = path;
		return static_cast<bool>(out);
	}

	bool Load(const fs::path& path, Run& run) {
		std::ifstream in(path);
		if (!in)
			return false;
		std::string sMagic;
		int nVersion = 0;
		if (!(in >> sMagic >> nVersion) || sMagic != MAGIC || nVersion != VERSION)
			return false;
		run = Run{};
		std::string sLine;
		StageRecord* pCur = nullptr;
		while (std::getline(in, sLine)) {
			if (sLine.empty())
				continue;
			std::istringstream iss(sLine);
			if (sLine.compare(0, 4, "god ") == 0) {
				std::string sKey;
				int nGod = 0;
				iss >> sKey >> nGod;
				run.bGodMode = (nGod != 0);
				continue;
			}
			if (sLine.compare(0, 6, "stage ") == 0) {
				StageRecord rec;
				std::string sKey;
				int nExit = 0, nCleared = 0;
				iss >> sKey >> rec.nStageIdx >> sKey >> nExit >> sKey;
				if (!ReadState(iss, rec.start))
					return false;
				iss >> sKey;
				if (!ReadState(iss, rec.end))
					return false;
				iss >> sKey >> rec.nTicks >> sKey >> nCleared >> sKey >> rec.nWarpStage;
				if (!iss || rec.nStageIdx < 1 || rec.nStageIdx > MAX_STAGE)
					return false;
				rec.bExitEnabled = (nExit != 0);
				rec.bCleared = (nCleared != 0);
				run.vStage.push_back(std::move(rec));
				pCur = &run.vStage.back();
				continue;
			}
			if (!pCur)
				return false;
			uint64_t tick = 0;
			int nInput = 0;
			if (!(iss >> tick >> nInput) || nInput < 0 || nInput >= static_cast<int>(Input::Count))
				return false;
			pCur->lInput.push_back({ tick, static_cast<Input>(nInput) });
		}
		return !run.vStage.empty();
	}

	std::vector<fs::path> List() {
		std::vector<fs::path> v;
		std::error_code ec;
		if (!fs::exists(GetDir(), ec))
			return v;
		for (const auto& entry : fs::directory_iterator(GetDir(), ec)) {
			if (entry.is_regular_file() && entry.path().extension() == L".txt")
				v.push_back(entry.path());
		}
		std::sort(v.begin(), v.end(), [](const fs::path& a, const fs::path& b) { return a.filename() > b.filename(); });
		return v;
	}

	bool SameState(const RunState& a, const RunState& b) {
		const PlayerPower& p = a.power;
		const PlayerPower& q = b.power;
		return a.nScore == b.nScore && a.nLives == b.nLives && a.nNextExtend == b.nNextExtend && p.weapon == q.weapon && p.nWeaponLv == q.nWeaponLv
			&& p.nSpeedLv == q.nSpeedLv && p.nShieldHP == q.nShieldHP && p.nTransparentTicks == q.nTransparentTicks && p.nCrushTicks == q.nCrushTicks;
	}

	std::string Describe(const RunState& s) {
		std::ostringstream o;
		WriteState(o, s);
		return o.str();
	}

}
