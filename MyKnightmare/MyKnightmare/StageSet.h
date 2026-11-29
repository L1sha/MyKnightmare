#pragma once

#include "StageData.h"

// 게임 시작 시점에 1~n 스테이지를 전부 미리 읽어두는 구조.
class StageSet {
public:
    bool LoadFromDir(const fs::path& dir, const tstring& sPrefix, tstring* psError = nullptr); // "Stage"

    const StageData& GetStage(const int nStage) const;
    int GetCount() const { return static_cast<int>(m_vStage.size()); }

private:
    std::vector<StageData> m_vStage;
};
