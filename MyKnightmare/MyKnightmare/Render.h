#pragma once

namespace Render {

	struct Point { int x = 0; int y = 0; };
	struct Rect { int x = 0; int y = 0; int w = 0; int h = 0; };
	struct Color { uint8_t r = 0; uint8_t g = 0; uint8_t b = 0; uint8_t a = 255; };

	enum class FontSize { Tiny, Small, Normal, Large, Count };
	enum class Align { Left, Center, Right };

	enum SpriteFlag : uint32_t {
		SF_None = 0,
		SF_FlipX = 1 << 0,
		SF_FlipY = 1 << 1,
	};

	class IRenderer {
	public:
		virtual ~IRenderer() = default;

		virtual bool Init(const HWND hwnd) = 0;
		virtual void Shutdown() = 0;

		virtual void SetLogicalSize(const int nWidth, const int nHeight, const int nScale) = 0;
		virtual Rect GetLogicalRect() const = 0;
		virtual int GetScale() const = 0;
		virtual Point ClientToLogical(const int nClientX, const int nClientY) const = 0;

		virtual int LoadTexture(const wchar_t* szPath, const bool bColorKey) = 0;
		virtual Point GetTextureSize(const int tex) const = 0;

		virtual bool BeginFrame(const Color clear) = 0;
		virtual void EndFrame() = 0;

		virtual void FillRect(const Rect& rc, const Color color) = 0;
		virtual void FrameRect(const Rect& rc, const int nThickness, const Color color) = 0;
		virtual void Line(const int x0, const int y0, const int x1, const int y1, const Color color) = 0;
		virtual void Sprite(const int tex, const Rect& rcDst, const Rect& rcSrc, const Color tint, const uint32_t nFlags) = 0;
		virtual void Text(const int x, const int y, const tstring& sText, const Color color, const FontSize font, const Align align) = 0;

		// 다음 EndFrame에서 Present 직전의 화면을 PNG로 저장
		virtual void RequestScreenshot(const fs::path& path) = 0;
	};

	bool Init(const HWND hwnd);
	void Shutdown();
	IRenderer& GetRenderer();

	inline void FillRect(const Rect& rc, const Color color) { GetRenderer().FillRect(rc, color); }
	inline void FrameRect(const Rect& rc, const int nThickness, const Color color) { GetRenderer().FrameRect(rc, nThickness, color); }
	inline void Line(const int x0, const int y0, const int x1, const int y1, const Color color) { GetRenderer().Line(x0, y0, x1, y1, color); }
	inline int LoadTexture(const wchar_t* szPath, const bool bColorKey = true) { return GetRenderer().LoadTexture(szPath, bColorKey); }
	inline Point GetTextureSize(const int tex) { return GetRenderer().GetTextureSize(tex); }
	inline void Sprite(const int tex, const Rect& rcDst, const Rect& rcSrc, const Color tint = { 255, 255, 255, 255 }, const uint32_t nFlags = SF_None) { GetRenderer().Sprite(tex, rcDst, rcSrc, tint, nFlags); }
	inline void Text(const int x, const int y, const tstring& sText, const Color color, const FontSize font = FontSize::Tiny, const Align align = Align::Left) { GetRenderer().Text(x, y, sText, color, font, align); }

	inline Rect LogicalRect() { return GetRenderer().GetLogicalRect(); }
	inline int GetScale() { return GetRenderer().GetScale(); }
	void SetLogicalSize(const int nWidth, const int nHeight, const int nScale); // 디바이스 리셋 후 복원해야 하므로 Render가 기억해둔다
	inline Point ClientToLogical(const int nClientX, const int nClientY) { return GetRenderer().ClientToLogical(nClientX, nClientY); }
	inline bool BeginFrame(const Color clear) { return GetRenderer().BeginFrame(clear); }
	inline void EndFrame() { GetRenderer().EndFrame(); }
	inline void RequestScreenshot(const fs::path& path) { GetRenderer().RequestScreenshot(path); }

}
