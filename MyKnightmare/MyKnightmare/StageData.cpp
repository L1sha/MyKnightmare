#include "stdafx.h"
#include "StageData.h"

namespace {

	tstring Widen(const std::string& s) { return tstring(s.begin(), s.end()); }

	void SetError(tstring* psError, const int nLine, const char* szMsg, const std::string& sDetail = "") {
		if (!psError)
			return;
		TCHAR sz[256];
		_stprintf_s(sz, 256, _T("line %d: %s %s"), nLine, Widen(szMsg).c_str(), Widen(sDetail).c_str());
		*psError = sz;
	}

	std::string Trim(const std::string& s) {
		const size_t nFirst = s.find_first_not_of(" \t\r");
		if (nFirst == std::string::npos)
			return "";
		const size_t nLast = s.find_last_not_of(" \t\r");
		return s.substr(nFirst, nLast - nFirst + 1);
	}

	bool CharToTile(const char ch, TileType* pOut) {
		switch (ch) {
		case '.':
			*pOut = TileType::Floor;
			return true;
		case '#':
			*pOut = TileType::Wall;
			return true;
		case '~':
			*pOut = TileType::Water;
			return true;
		case '=':
			*pOut = TileType::Bridge;
			return true;
		default:
			return false;
		}
	}

	bool ParseObjectKind(const std::string& s, StageObject* pObj) {
		static constexpr struct { const char* szKey; StageObject::Kind kind; ItemType item; } KIND[] = {
			{ "life", StageObject::Kind::Block, ItemType::Life },
			{ "p500", StageObject::Kind::Block, ItemType::Points500 },
			{ "bomb", StageObject::Kind::Block, ItemType::Bomb },
			{ "freeze", StageObject::Kind::Block, ItemType::Freeze },
			{ "grey", StageObject::Kind::Grey, ItemType::None },
			{ "exit", StageObject::Kind::Exit, ItemType::None },
			{ "bridge", StageObject::Kind::Bridge, ItemType::None },
			{ "passage", StageObject::Kind::Passage, ItemType::None },
		};
		for (const auto& k : KIND) {
			if (s == k.szKey) {
				pObj->kind = k.kind;
				pObj->item = k.item;
				return true;
			}
		}
		return false;
	}

}

TileType StageData::GetTile(const int nCol, const int nRow) const {
	if (nCol < 0 || nCol >= VIEW_COLS || nRow < 0 || nRow >= STRIP_ROWS)
		return TileType::None;
	return m_vTile[nRow * VIEW_COLS + nCol];
}

bool StageData::LoadFromFile(const fs::path& path, tstring* psError) {
	std::ifstream fin(path);
	if (!fin) {
		SetError(psError, 0, "cannot open file");
		return false;
	}

	std::ostringstream oss;
	oss << fin.rdbuf();
	return LoadFromText(oss.str(), psError);
}

bool StageData::LoadFromText(const std::string& sText, tstring* psError) {
	std::istringstream fin(sText);

	*this = StageData{};

	bool bInGrid = false;
	bool bGridDone = false;
	int nLine = 0;
	std::string sLine;

	while (std::getline(fin, sLine)) {
		++nLine;
		const std::string sTrim = Trim(sLine);

		if (bInGrid) {
			if (sTrim == "end") {
				bInGrid = false;
				bGridDone = true;
				continue;
			}
			if (static_cast<int>(sTrim.size()) != VIEW_COLS) {
				SetError(psError, nLine, "grid row must be 32 wide");
				return false;
			}
			for (const char ch : sTrim) {
				TileType tile = TileType::Floor;
				if (!CharToTile(ch, &tile)) {
					SetError(psError, nLine, "unknown tile", std::string(1, ch));
					return false;
				}
				m_vTile.push_back(tile);
			}
			continue;
		}

		if (sTrim.empty() || sTrim[0] == '#')
			continue;

		std::istringstream iss(sTrim);
		std::string sKey;
		iss >> sKey;

		if (sKey == "stage") {
			iss >> m_nStage;
			if (m_nStage < 1 || m_nStage > MAX_STAGE) {
				SetError(psError, nLine, "stage out of range");
				return false;
			}
		}
		else if (sKey == "music" || sKey == "bossmusic") {
			std::string sId;
			iss >> sId;
			(sKey == "music" ? m_sMusic : m_sBossMusic) = _T("musica_") + Widen(sId);
		}
		else if (sKey == "grid") {
			if (bGridDone) {
				SetError(psError, nLine, "grid defined twice");
				return false;
			}
			bInGrid = true;
		}
		else if (sKey == "obj") {
			StageObject obj;
			std::string sKind;
			int nHidden = 0;
			iss >> sKind >> nHidden >> obj.nHits >> obj.nCol >> obj.nRow >> obj.nX >> obj.nHeight >> obj.nExtra;
			if (!iss || !ParseObjectKind(sKind, &obj)) {
				SetError(psError, nLine, "bad obj", sKind);
				return false;
			}
			obj.bHidden = (nHidden != 0);
			m_vObject.push_back(obj);
		}
		else if (sKey == "item") {
			ItemEvent ev;
			int nSelect = 0;
			iss >> ev.nStep >> nSelect;
			ev.kind = (nSelect != 0) ? CrystalKind::Power : CrystalKind::Weapon;
			m_vItem.push_back(ev);
		}
		else if (sKey == "wave") {
			std::string s1, s2;
			iss >> s1 >> s2;
			if (!iss) {
				SetError(psError, nLine, "bad wave");
				return false;
			}
			m_vWave.push_back(static_cast<uint16_t>((std::stoi(s1, nullptr, 16) << 8) | std::stoi(s2, nullptr, 16)));
		}
		else {
			SetError(psError, nLine, "unknown keyword", sKey);
			return false;
		}
	}

	if (bInGrid) {
		SetError(psError, nLine, "grid block is not closed with end");
		return false;
	}
	if (static_cast<int>(m_vTile.size()) != STRIP_ROWS * VIEW_COLS) {
		SetError(psError, nLine, "grid must have 244 rows");
		return false;
	}

	return true;
}
