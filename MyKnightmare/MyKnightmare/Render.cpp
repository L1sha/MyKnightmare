#include "stdafx.h"
#include "Renderer_D3D9.h"

namespace Render {

	namespace {

		IRenderer* g_pRenderer = nullptr;
		int g_nLogicalW = 0;
		int g_nLogicalH = 0;
		int g_nScale = 1;

	}

	bool Init(const HWND hwnd) {
		IRenderer* pRenderer = CreateRendererD3D9();
		if (!pRenderer || !pRenderer->Init(hwnd))
			return false;

		g_pRenderer = pRenderer;
		return true;
	}

	void Shutdown() {
		if (g_pRenderer) {
			g_pRenderer->Shutdown();
			g_pRenderer = nullptr;
		}
	}

	void SetLogicalSize(const int nWidth, const int nHeight, const int nScale) {
		g_nLogicalW = nWidth;
		g_nLogicalH = nHeight;
		g_nScale = nScale;
		g_pRenderer->SetLogicalSize(nWidth, nHeight, nScale);
	}

	IRenderer& GetRenderer() {
		return *g_pRenderer;
	}

}
