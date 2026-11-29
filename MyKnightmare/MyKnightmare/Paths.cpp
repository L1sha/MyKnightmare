#include "stdafx.h"
#include "Paths.h"

namespace Path {

	fs::path GetExeDir() {
		wchar_t szPath[MAX_PATH];
		const DWORD nLen = GetModuleFileNameW(nullptr, szPath, MAX_PATH);
		return fs::path(szPath, szPath + nLen).parent_path();
	}

	fs::path GetMapDefaultDir() {
		return GetExeDir() / _T("map") / _T("default");
	}

	fs::path GetAssetDir() {
		return GetExeDir() / _T("assets");
	}

	fs::path GetScreenshotDir() {
		return GetExeDir() / _T("screenshots");
	}

}
