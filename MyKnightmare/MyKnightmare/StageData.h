#pragma once

// 스테이지 파일(map/default/StageNN.map)

// 떠다니는 아이템
struct ItemEvent {
	int nStep = 0;
	CrystalKind kind = CrystalKind::Power;
};

// 지형 위에 overlap되는 오브젝트
struct StageObject {
	enum class Kind {
		Block,    // ‘?’ 블록
		Grey,     // 회색 블록
		Exit,     // 비밀 출구 (워프)
		Bridge,   // 물 위 4x4 다리
		Passage,  // 화면 좌우 통로 (반대편으로 순간 이동)
	};

	Kind kind = Kind::Block;
	ItemType item = ItemType::None;
	bool bHidden = false;
	int nHits = 0;
	int nCol = 0;
	int nRow = 0;
	int nX = 0;
	int nHeight = 16;
	int nExtra = 0;
};

class StageData {
public:
	bool LoadFromFile(const fs::path& path, tstring* psError = nullptr);
	bool LoadFromText(const std::string& sText, tstring* psError = nullptr);

	TileType GetTile(const int nCol, const int nRow) const;

	int m_nStage = 1;
	tstring m_sMusic;
	tstring m_sBossMusic;
	std::vector<TileType> m_vTile;
	std::vector<StageObject> m_vObject;
	std::vector<ItemEvent> m_vItem;
	std::vector<uint16_t> m_vWave;
};

