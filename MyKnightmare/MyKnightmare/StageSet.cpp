#include "stdafx.h"
#include "StageSet.h"

bool StageSet::LoadFromDir(const fs::path& dir, const tstring& sPrefix, tstring* psError) {
    m_vStage.clear();

    for (int nIdx = 1; nIdx <= MAX_STAGE; ++nIdx) {
        TCHAR sz[32];
        _stprintf_s(sz, 32, _T("%s%02d.map"), sPrefix.c_str(), nIdx);
        const fs::path path = dir / sz;
        if (!fs::exists(path))
            break;

        StageData stage;
        tstring sError;
        if (!stage.LoadFromFile(path, &sError)) {
            if (psError)
                *psError = tstring(sz) + _T(" ") + sError;
            return false;
        }
        m_vStage.push_back(std::move(stage));
    }

    if (m_vStage.empty() && psError)
        *psError = _T("NO STAGE FILES");
    return !m_vStage.empty();
}

const StageData& StageSet::GetStage(const int nStage) const {
    const int nIdx = std::clamp(nStage, 1, GetCount()) - 1;
    return m_vStage[nIdx];
}
