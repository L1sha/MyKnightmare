#include "stdafx.h"
#include "Sprites.h"
#include "Paths.h"

namespace Sprites {

	namespace {

		int g_tex = 0;
		int g_texFont = 0;
		int g_texBridge = 0;
		int g_aTexStage[MAX_STAGE] = {};

		std::unordered_map<std::string, Frame> g_mapFrame;
		std::unordered_map<wchar_t, Render::Point> g_mapGlyph;
		const Frame g_empty{};

		constexpr int GLYPH_SIZE = 8;

		void LoadFrames() {
			std::ifstream fin(Path::GetAssetDir() / _T("sprites.txt"));
			std::string sLine;
			while (std::getline(fin, sLine)) {
				if (sLine.empty() || sLine[0] == '#')
					continue;
				std::istringstream iss(sLine);
				std::string sName;
				Frame frame;
				if (iss >> sName >> frame.src.x >> frame.src.y >> frame.src.w >> frame.src.h >> frame.ox >> frame.oy)
					g_mapFrame[sName] = frame;
			}
		}

		void LoadGlyphs() {
			std::ifstream fin(Path::GetAssetDir() / _T("font_msx.txt"));
			std::string sLine;
			while (std::getline(fin, sLine)) {
				if (sLine.empty() || sLine[0] == '#')
					continue;
				std::istringstream iss(sLine);
				int nCode = 0;
				Render::Point pt;
				if (iss >> nCode >> pt.x >> pt.y)
					g_mapGlyph[static_cast<wchar_t>(nCode)] = pt;
			}
		}

	}

	void Init() {
		GetTexture();
		if (g_mapFrame.empty())
			LoadFrames();
		if (g_mapGlyph.empty())
			LoadGlyphs();
		if (g_texFont == 0)
			g_texFont = Render::LoadTexture((Path::GetAssetDir() / Asset::Font).c_str());
	}

	int GetTexture() {
		if (g_tex == 0)
			g_tex = Render::LoadTexture((Path::GetAssetDir() / Asset::Sprites).c_str());
		return g_tex;
	}

	int GetStageTexture(const int nStage) {
		const int nIdx = std::clamp(nStage, 1, MAX_STAGE) - 1;
		if (g_aTexStage[nIdx] == 0) {
			TCHAR sz[32];
			_stprintf_s(sz, 32, _T("stage%d.png"), nIdx + 1);
			g_aTexStage[nIdx] = Render::LoadTexture((Path::GetAssetDir() / sz).c_str(), false);
		}
		return g_aTexStage[nIdx];
	}

	int GetBridgeTexture() {
		if (g_texBridge == 0)
			g_texBridge = Render::LoadTexture((Path::GetAssetDir() / Asset::Bridge).c_str(), false);
		return g_texBridge;
	}

	const Frame& Get(const std::string& sName) {
		const auto it = g_mapFrame.find(sName);
		if (it != g_mapFrame.end())
			return it->second;

		static std::unordered_set<std::string> s_setWarned;
		if (s_setWarned.insert(sName).second)
			OutputDebugStringA(("[Sprites] missing frame: " + sName + "\n").c_str());
		return g_empty;
	}

	void Draw(const Frame& frame, const int x, const int y, const Render::Color tint, const uint32_t nFlags) {
		if (frame.src.w <= 0)
			return;
		Render::Sprite(GetTexture(), { x + frame.ox, y + frame.oy, frame.src.w, frame.src.h }, frame.src, tint, nFlags);
	}

	void DrawMsxText(const int x, const int y, const tstring& sText, const Render::Color tint) {
		int nX = x;
		for (const wchar_t ch : sText) {
			const auto it = g_mapGlyph.find(static_cast<wchar_t>(towupper(ch)));
			if (it != g_mapGlyph.end())
				Render::Sprite(g_texFont, { nX, y, GLYPH_SIZE, GLYPH_SIZE }, { it->second.x, it->second.y, GLYPH_SIZE, GLYPH_SIZE }, tint);
			nX += GLYPH_SIZE;
		}
	}


}
