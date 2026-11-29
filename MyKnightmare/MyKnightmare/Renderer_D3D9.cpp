#include "stdafx.h"
#include "Renderer_D3D9.h"
#include "Font.h"
#include "Paths.h"

#include <d3d9.h>
#include <wincodec.h>

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "windowscodecs.lib")

namespace Render {

	namespace {

		struct Vtx {
			float x, y, z, rhw;
			D3DCOLOR color;
			float u, v;
		};
		constexpr DWORD FVF = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

		constexpr D3DCOLOR ToD3DColor(const Color c) {
			return D3DCOLOR_ARGB(c.a, c.r, c.g, c.b);
		}

	}

	class RendererD3D9 final : public IRenderer, public Singleton<RendererD3D9> {
		MAKE_SINGLETON(RendererD3D9)

	public:
		bool Init(const HWND hwnd) override;
		void Shutdown() override;

		void SetLogicalSize(const int nWidth, const int nHeight, const int nScale) override;
		Rect GetLogicalRect() const override { return { 0, 0, m_nLogicalW, m_nLogicalH }; }
		int GetScale() const override { return m_nScale; }
		Point ClientToLogical(const int nClientX, const int nClientY) const override { return { nClientX / m_nScale, nClientY / m_nScale }; }

		int LoadTexture(const wchar_t* szPath, const bool bColorKey) override;
		Point GetTextureSize(const int tex) const override;

		bool BeginFrame(const Color clear) override;
		void EndFrame() override;

		void FillRect(const Rect& rc, const Color color) override;
		void FrameRect(const Rect& rc, const int nThickness, const Color color) override;
		void Line(const int x0, const int y0, const int x1, const int y1, const Color color) override;
		void Sprite(const int tex, const Rect& rcDst, const Rect& rcSrc, const Color tint, const uint32_t nFlags) override;
		void Text(const int x, const int y, const tstring& sText, const Color color, const FontSize font, const Align align) override;
		void RequestScreenshot(const fs::path& path) override { m_pathScreenshot = path; }

	private:
		struct TextureEntry {
			IDirect3DTexture9* pTex = nullptr;
			int nW = 0;
			int nH = 0;
		};

		D3DPRESENT_PARAMETERS MakePresentParams(const int nDeviceW, const int nDeviceH) const;
		bool ResetDevice();
		void ApplyRenderStates();
		bool CreateWhiteTexture();
		IDirect3DTexture9* LoadTextureRaw(const wchar_t* szPath, int* pnW, int* pnH, const bool bColorKey = true);
		const TextureEntry* FindTexture(const int tex) const;
		IDirect3DTexture9* GetFontTexture();

		Rect ToDevice(const Rect& rc) const { return { rc.x * m_nScale, rc.y * m_nScale, rc.w * m_nScale, rc.h * m_nScale }; }
		void PushQuad(IDirect3DTexture9* pTex, const float x0, const float y0, const float x1, const float y1,
			const float u0, const float v0, const float u1, const float v1, const D3DCOLOR color);
		void DrawTexturedQuad(IDirect3DTexture9* pTex, const int x, const int y, const int w, const int h,
			const float u0, const float v0, const float u1, const float v1, const Color tint);
		void Flush();
		bool SaveBackBuffer(const fs::path& path);

		HWND m_hwnd = NULL;
		IDirect3D9* m_pD3D = nullptr;
		IDirect3DDevice9* m_pDevice = nullptr;
		IDirect3DTexture9* m_pWhiteTex = nullptr;

		int m_nLogicalW = 0;
		int m_nLogicalH = 0;
		int m_nScale = 1;

		std::vector<TextureEntry> m_vTex; // 핸들 = 인덱스 + 1
		std::vector<Vtx> m_vBatch;
		IDirect3DTexture9* m_pCurBatchTex = nullptr;

		IDirect3DTexture9* m_pFontTex = nullptr;
		fs::path m_pathScreenshot;
	};

	D3DPRESENT_PARAMETERS RendererD3D9::MakePresentParams(const int nDeviceW, const int nDeviceH) const {
		D3DPRESENT_PARAMETERS pp{};
		pp.Windowed = TRUE;
		pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
		pp.BackBufferFormat = D3DFMT_UNKNOWN;
		pp.BackBufferWidth = std::max(1, nDeviceW);
		pp.BackBufferHeight = std::max(1, nDeviceH);
		pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
		pp.hDeviceWindow = m_hwnd;
		return pp;
	}

	void RendererD3D9::ApplyRenderStates() {
		m_pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
		m_pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
		m_pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		m_pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		m_pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		m_pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

		m_pDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		m_pDevice->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
		m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		m_pDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);

		m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
		m_pDevice->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

		m_pDevice->SetFVF(FVF);
	}

	bool RendererD3D9::CreateWhiteTexture() {
		if (FAILED(m_pDevice->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &m_pWhiteTex, nullptr)))
			return false;

		D3DLOCKED_RECT lr;
		if (SUCCEEDED(m_pWhiteTex->LockRect(0, &lr, nullptr, 0))) {
			*static_cast<DWORD*>(lr.pBits) = 0xFFFFFFFF;
			m_pWhiteTex->UnlockRect(0);
		}
		return true;
	}

	bool RendererD3D9::Init(const HWND hwnd) {
		m_hwnd = hwnd;

		m_pD3D = Direct3DCreate9(D3D_SDK_VERSION);
		if (!m_pD3D)
			return false;

		const D3DPRESENT_PARAMETERS pp = MakePresentParams(m_nLogicalW * m_nScale, m_nLogicalH * m_nScale);

		HRESULT hr = m_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
			D3DCREATE_HARDWARE_VERTEXPROCESSING, const_cast<D3DPRESENT_PARAMETERS*>(&pp), &m_pDevice);
		if (FAILED(hr)) {
			D3DPRESENT_PARAMETERS pp2 = pp;
			hr = m_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
				D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp2, &m_pDevice);
		}
		if (FAILED(hr)) {
			m_pD3D->Release();
			m_pD3D = nullptr;
			return false;
		}

		ApplyRenderStates();
		if (!CreateWhiteTexture()) {
			Shutdown();
			return false;
		}
		return true;
	}

	void RendererD3D9::Shutdown() {
		for (TextureEntry& entry : m_vTex) {
			if (entry.pTex)
				entry.pTex->Release();
		}
		m_vTex.clear();

		if (m_pFontTex) {
			m_pFontTex->Release();
			m_pFontTex = nullptr;
		}
		if (m_pWhiteTex) {
			m_pWhiteTex->Release();
			m_pWhiteTex = nullptr;
		}
		if (m_pDevice) {
			m_pDevice->Release();
			m_pDevice = nullptr;
		}
		if (m_pD3D) {
			m_pD3D->Release();
			m_pD3D = nullptr;
		}
	}

	bool RendererD3D9::ResetDevice() {
		if (!m_pDevice)
			return false;

		D3DPRESENT_PARAMETERS pp = MakePresentParams(m_nLogicalW * m_nScale, m_nLogicalH * m_nScale);
		if (FAILED(m_pDevice->Reset(&pp)))
			return false;

		ApplyRenderStates();
		return true;
	}

	void RendererD3D9::SetLogicalSize(const int nWidth, const int nHeight, const int nScale) {
		m_nLogicalW = nWidth;
		m_nLogicalH = nHeight;
		m_nScale = nScale > 0 ? nScale : 1;

		const int nDeviceW = m_nLogicalW * m_nScale;
		const int nDeviceH = m_nLogicalH * m_nScale;

		RECT rc = { 0, 0, nDeviceW, nDeviceH };
		AdjustWindowRect(&rc, static_cast<DWORD>(GetWindowLongPtr(m_hwnd, GWL_STYLE)), FALSE);
		SetWindowPos(m_hwnd, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);

		if (m_pDevice)
			ResetDevice();
	}

	IDirect3DTexture9* RendererD3D9::GetFontTexture() {
		if (!m_pFontTex) {
			int nW = 0, nH = 0;
			m_pFontTex = LoadTextureRaw((Path::GetAssetDir() / _T("Font.png")).c_str(), &nW, &nH);
		}
		return m_pFontTex;
	}

	bool RendererD3D9::BeginFrame(const Color clear) {
		if (!m_pDevice)
			return false;

		const HRESULT hrCoop = m_pDevice->TestCooperativeLevel();
		if (hrCoop == D3DERR_DEVICELOST)
			return false;
		if (hrCoop == D3DERR_DEVICENOTRESET) {
			if (!ResetDevice())
				return false;
		}

		m_pDevice->Clear(0, nullptr, D3DCLEAR_TARGET, ToD3DColor(clear), 1.0f, 0);
		m_pDevice->BeginScene();
		m_vBatch.clear();
		m_pCurBatchTex = nullptr;
		return true;
	}

	void RendererD3D9::EndFrame() {
		if (!m_pDevice)
			return;

		Flush();
		m_pDevice->EndScene();

		// DISCARD 스왑이라 Present 뒤에는 백버퍼 내용이 보장되지 않는다
		if (!m_pathScreenshot.empty()) {
			SaveBackBuffer(m_pathScreenshot);
			m_pathScreenshot.clear();
		}
		m_pDevice->Present(nullptr, nullptr, nullptr, nullptr);
	}

	bool RendererD3D9::SaveBackBuffer(const fs::path& path) {
		IDirect3DSurface9* pBack = nullptr;
		if (FAILED(m_pDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &pBack)))
			return false;

		D3DSURFACE_DESC desc;
		pBack->GetDesc(&desc);
		IDirect3DSurface9* pSys = nullptr;
		HRESULT hr = m_pDevice->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &pSys, nullptr);
		if (SUCCEEDED(hr))
			hr = m_pDevice->GetRenderTargetData(pBack, pSys);
		pBack->Release();
		if (FAILED(hr)) {
			if (pSys)
				pSys->Release();
			return false;
		}

		IWICImagingFactory* pFactory = nullptr;
		IWICStream* pStream = nullptr;
		IWICBitmapEncoder* pEncoder = nullptr;
		IWICBitmapFrameEncode* pFrame = nullptr;
		D3DLOCKED_RECT lr{};

		hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory));
		if (SUCCEEDED(hr))
			hr = pFactory->CreateStream(&pStream);
		if (SUCCEEDED(hr))
			hr = pStream->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
		if (SUCCEEDED(hr))
			hr = pFactory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &pEncoder);
		if (SUCCEEDED(hr))
			hr = pEncoder->Initialize(pStream, WICBitmapEncoderNoCache);
		if (SUCCEEDED(hr))
			hr = pEncoder->CreateNewFrame(&pFrame, nullptr);
		if (SUCCEEDED(hr))
			hr = pFrame->Initialize(nullptr);
		if (SUCCEEDED(hr))
			hr = pFrame->SetSize(desc.Width, desc.Height);
		// PNG 인코더는 32bppBGR을 받지 않고 24bpp로 바꿔버리므로 BGRA로 쓰고 알파를 채운다
		WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
		if (SUCCEEDED(hr))
			hr = pFrame->SetPixelFormat(&format);
		if (SUCCEEDED(hr) && format != GUID_WICPixelFormat32bppBGRA)
			hr = E_FAIL;
		if (SUCCEEDED(hr))
			hr = pSys->LockRect(&lr, nullptr, 0);
		if (SUCCEEDED(hr)) {
			for (UINT row = 0; row < desc.Height; ++row) {
				uint8_t* pRow = static_cast<uint8_t*>(lr.pBits) + row * lr.Pitch;
				for (UINT col = 0; col < desc.Width; ++col)
					pRow[col * 4 + 3] = 255;
			}
			hr = pFrame->WritePixels(desc.Height, lr.Pitch, lr.Pitch * desc.Height, static_cast<BYTE*>(lr.pBits));
			pSys->UnlockRect();
		}
		if (SUCCEEDED(hr))
			hr = pFrame->Commit();
		if (SUCCEEDED(hr))
			hr = pEncoder->Commit();

		if (pFrame) pFrame->Release();
		if (pEncoder) pEncoder->Release();
		if (pStream) pStream->Release();
		if (pFactory) pFactory->Release();
		pSys->Release();
		return SUCCEEDED(hr);
	}

	void RendererD3D9::PushQuad(IDirect3DTexture9* pTex, const float x0, const float y0, const float x1, const float y1,
		const float u0, const float v0, const float u1, const float v1, const D3DCOLOR color) {
		if (pTex != m_pCurBatchTex) {
			Flush();
			m_pCurBatchTex = pTex;
		}

		const Vtx v[6] = {
			{ x0, y0, 0, 1, color, u0, v0 },
			{ x1, y0, 0, 1, color, u1, v0 },
			{ x0, y1, 0, 1, color, u0, v1 },
			{ x1, y0, 0, 1, color, u1, v0 },
			{ x1, y1, 0, 1, color, u1, v1 },
			{ x0, y1, 0, 1, color, u0, v1 },
		};
		m_vBatch.insert(m_vBatch.end(), v, v + 6);
	}

	void RendererD3D9::DrawTexturedQuad(IDirect3DTexture9* pTex, const int x, const int y, const int w, const int h,
		const float u0, const float v0, const float u1, const float v1, const Color tint) {
		const float x0 = static_cast<float>(x) - 0.5f;
		const float y0 = static_cast<float>(y) - 0.5f;
		const float x1 = static_cast<float>(x + w) - 0.5f;
		const float y1 = static_cast<float>(y + h) - 0.5f;
		PushQuad(pTex, x0, y0, x1, y1, u0, v0, u1, v1, ToD3DColor(tint));
	}

	void RendererD3D9::Flush() {
		if (m_vBatch.empty() || !m_pDevice)
			return;

		m_pDevice->SetTexture(0, m_pCurBatchTex);
		m_pDevice->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(m_vBatch.size() / 3), m_vBatch.data(), sizeof(Vtx));
		m_vBatch.clear();
	}

	void RendererD3D9::FillRect(const Rect& rc, const Color color) {
		if (!m_pDevice || color.a == 0)
			return;

		const Rect d = ToDevice(rc);
		DrawTexturedQuad(m_pWhiteTex, d.x, d.y, d.w, d.h, 0.0f, 0.0f, 1.0f, 1.0f, color);
	}

	void RendererD3D9::FrameRect(const Rect& rc, const int nThickness, const Color color) {
		if (!m_pDevice || color.a == 0)
			return;

		const int nT = nThickness > 0 ? nThickness : 1;
		FillRect({ rc.x, rc.y, rc.w, nT }, color);
		FillRect({ rc.x, rc.y + rc.h - nT, rc.w, nT }, color);
		FillRect({ rc.x, rc.y + nT, nT, rc.h - nT * 2 }, color);
		FillRect({ rc.x + rc.w - nT, rc.y + nT, nT, rc.h - nT * 2 }, color);
	}

	void RendererD3D9::Line(const int x0, const int y0, const int x1, const int y1, const Color color) {
		if (!m_pDevice)
			return;

		Flush();
		m_pDevice->SetTexture(0, m_pWhiteTex);
		const D3DCOLOR c = ToD3DColor(color);
		const Vtx v[2] = {
			{ x0 * static_cast<float>(m_nScale) - 0.5f, y0 * static_cast<float>(m_nScale) - 0.5f, 0, 1, c, 0, 0 },
			{ x1 * static_cast<float>(m_nScale) - 0.5f, y1 * static_cast<float>(m_nScale) - 0.5f, 0, 1, c, 0, 0 },
		};
		m_pDevice->DrawPrimitiveUP(D3DPT_LINELIST, 1, v, sizeof(Vtx));
		m_pCurBatchTex = nullptr;
	}

	void RendererD3D9::Sprite(const int tex, const Rect& rcDst, const Rect& rcSrc, const Color tint, const uint32_t nFlags) {
		if (!m_pDevice)
			return;

		const TextureEntry* pEntry = FindTexture(tex);
		if (!pEntry) {
			FillRect(rcDst, tint);
			return;
		}

		float u0 = pEntry->nW > 0 ? static_cast<float>(rcSrc.x) / pEntry->nW : 0.0f;
		float v0 = pEntry->nH > 0 ? static_cast<float>(rcSrc.y) / pEntry->nH : 0.0f;
		float u1 = pEntry->nW > 0 ? static_cast<float>(rcSrc.x + rcSrc.w) / pEntry->nW : 1.0f;
		float v1 = pEntry->nH > 0 ? static_cast<float>(rcSrc.y + rcSrc.h) / pEntry->nH : 1.0f;
		if (nFlags & SF_FlipX)
			std::swap(u0, u1);
		if (nFlags & SF_FlipY)
			std::swap(v0, v1);

		const Rect d = ToDevice(rcDst);
		DrawTexturedQuad(pEntry->pTex, d.x, d.y, d.w, d.h, u0, v0, u1, v1, tint);
	}

	IDirect3DTexture9* RendererD3D9::LoadTextureRaw(const wchar_t* szPath, int* pnW, int* pnH, const bool bColorKey) {
		if (!m_pDevice)
			return nullptr;

		IWICImagingFactory* pFactory = nullptr;
		if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pFactory))))
			return nullptr;

		IWICBitmapDecoder* pDecoder = nullptr;
		IWICBitmapFrameDecode* pFrame = nullptr;
		IWICFormatConverter* pConverter = nullptr;
		IDirect3DTexture9* pTex = nullptr;

		HRESULT hr = pFactory->CreateDecoderFromFilename(szPath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &pDecoder);
		if (SUCCEEDED(hr))
			hr = pDecoder->GetFrame(0, &pFrame);
		if (SUCCEEDED(hr))
			hr = pFactory->CreateFormatConverter(&pConverter);
		if (SUCCEEDED(hr))
			hr = pConverter->Initialize(pFrame, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);

		UINT nW = 0, nH = 0;
		if (SUCCEEDED(hr))
			hr = pConverter->GetSize(&nW, &nH);

		if (SUCCEEDED(hr))
			hr = m_pDevice->CreateTexture(nW, nH, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &pTex, nullptr);

		if (SUCCEEDED(hr)) {
			D3DLOCKED_RECT lr;
			if (SUCCEEDED(pTex->LockRect(0, &lr, nullptr, 0))) {
				pConverter->CopyPixels(nullptr, lr.Pitch, lr.Pitch * nH, static_cast<BYTE*>(lr.pBits));

				// 스프라이트는 순수 검정을 투명으로. 배경(스테이지 지도)은 불투명 그대로
				for (UINT row = 0; bColorKey && row < nH; ++row) {
					uint8_t* pRow = static_cast<uint8_t*>(lr.pBits) + row * lr.Pitch;
					for (UINT col = 0; col < nW; ++col) {
						uint8_t* p = pRow + col * 4;
						if (p[0] == 0 && p[1] == 0 && p[2] == 0)
							p[3] = 0;
					}
				}
				pTex->UnlockRect(0);
			}
		}

		if (pConverter) pConverter->Release();
		if (pFrame) pFrame->Release();
		if (pDecoder) pDecoder->Release();
		pFactory->Release();

		if (FAILED(hr) || !pTex) {
			if (pTex)
				pTex->Release();
			return nullptr;
		}

		*pnW = static_cast<int>(nW);
		*pnH = static_cast<int>(nH);
		return pTex;
	}

	int RendererD3D9::LoadTexture(const wchar_t* szPath, const bool bColorKey) {
		int nW = 0, nH = 0;
		IDirect3DTexture9* pTex = LoadTextureRaw(szPath, &nW, &nH, bColorKey);
		if (!pTex)
			return 0;

		m_vTex.push_back({ pTex, nW, nH });
		return static_cast<int>(m_vTex.size());
	}

	const RendererD3D9::TextureEntry* RendererD3D9::FindTexture(const int tex) const {
		if (tex <= 0 || tex > static_cast<int>(m_vTex.size()) || !m_vTex[tex - 1].pTex)
			return nullptr;
		return &m_vTex[tex - 1];
	}

	Point RendererD3D9::GetTextureSize(const int tex) const {
		const TextureEntry* pEntry = FindTexture(tex);
		if (!pEntry)
			return { 0, 0 };
		return { pEntry->nW, pEntry->nH };
	}

	void RendererD3D9::Text(const int x, const int y, const tstring& sText, const Color color, const FontSize font, const Align align) {
		if (!m_pDevice || sText.empty())
			return;

		IDirect3DTexture9* pFontTex = GetFontTexture();
		if (!pFontTex)
			return;

		const float fScale = static_cast<float>(Font::GetPixelHeight(font) * m_nScale) / 8.0f;

		float fTotalW = 0.0f;
		for (const wchar_t ch : sText)
			fTotalW += Font::GetAdvance(ch) * fScale;

		float fDeviceX = static_cast<float>(x * m_nScale);
		if (align == Align::Center)
			fDeviceX -= fTotalW / 2.0f;
		else if (align == Align::Right)
			fDeviceX -= fTotalW;
		const float fDeviceY = static_cast<float>(y * m_nScale);

		for (const wchar_t ch : sText) {
			const Rect* pRc = Font::FindGlyph(towupper(ch));
			if (pRc) {
				const float w = pRc->w * fScale;
				const float h = pRc->h * fScale;
				const float u0 = static_cast<float>(pRc->x) / Font::TEX_W;
				const float v0 = static_cast<float>(pRc->y) / Font::TEX_H;
				const float u1 = static_cast<float>(pRc->x + pRc->w) / Font::TEX_W;
				const float v1 = static_cast<float>(pRc->y + pRc->h) / Font::TEX_H;
				PushQuad(pFontTex, fDeviceX - 0.5f, fDeviceY - 0.5f, fDeviceX + w - 0.5f, fDeviceY + h - 0.5f, u0, v0, u1, v1, ToD3DColor(color));
			}
			fDeviceX += Font::GetAdvance(ch) * fScale;
		}
	}

	IRenderer* CreateRendererD3D9() {
		return RendererD3D9::GetInstance();
	}

}
