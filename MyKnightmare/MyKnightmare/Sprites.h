#pragma once

namespace Sprites {

	struct Frame {
		Render::Rect src;
		int ox = 0;
		int oy = 0;
	};

	void Init();
	int GetTexture();
	int GetStageTexture(const int nStage); // 맵 256x1952
	int GetBridgeTexture();                // 다리 32x32

	const Frame& Get(const std::string& sName);

	void Draw(const Frame& frame, const int x, const int y, const Render::Color tint = { 255, 255, 255, 255 }, const uint32_t nFlags = Render::SF_None);
	inline void Draw(const std::string& sName, const int x, const int y, const Render::Color tint = { 255, 255, 255, 255 }) { Draw(Get(sName), x, y, tint); }

	void DrawMsxText(const int x, const int y, const tstring& sText, const Render::Color tint = { 255, 255, 255, 255 });

}
