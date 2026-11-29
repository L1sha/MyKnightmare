#include "stdafx.h"
#include "Sound.h"
#include "Paths.h"

#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

namespace Sound {

	namespace {

		constexpr int VOLUME = 500;
		constexpr int VOICE_COUNT = 3;

		enum VoiceId {
			VoiceFirst = 0,
			VoiceSecond = 1,
			VoiceThird = 2,
		};
		enum : int {
			SecondVoiceFrom = 0x18,
			FirstVoiceFrom = 0x1A,
		};

		tstring g_sBgm;
		bool g_bBgmOpen = false;
		bool g_bEnabled = true;

		// PSG 3채널
		struct Voice {
			int nPiece = -1;
			tstring sAlias;
			uint64_t tEnd = 0;
		};
		Voice g_aVoice[VOICE_COUNT];
		std::unordered_map<int, uint64_t> g_mapLength;

		bool Mci(const tstring& sCmd) {
			return mciSendString(sCmd.c_str(), nullptr, 0, NULL) == 0;
		}

		tstring Query(const tstring& sCmd) {
			TCHAR sz[64] = {};
			mciSendString(sCmd.c_str(), sz, 64, NULL);
			return sz;
		}

		tstring PathOf(const tstring& sName) {
			return (Path::GetAssetDir() / _T("bgm") / (sName + _T(".mp3"))).native();
		}

		tstring EffectAlias(const int nPiece) {
			TCHAR sz[16];
			_stprintf_s(sz, 16, _T("se%02X"), nPiece);
			return sz;
		}

		int VoiceOf(const int nPiece) {
			const int n = nPiece & 0x3F;
			if (n < SecondVoiceFrom)
				return VoiceThird;
			if (n < FirstVoiceFrom)
				return VoiceSecond;
			return VoiceFirst;
		}

		bool OpenEffect(const int nPiece) {
			if (g_mapLength.count(nPiece))
				return g_mapLength[nPiece] > 0;
			TCHAR sName[16];
			_stprintf_s(sName, 16, _T("se_%02X"), nPiece);
			const tstring sAlias = EffectAlias(nPiece);
			uint64_t nLen = 0;
			if (Mci(_T("open \"") + PathOf(sName) + _T("\" type mpegvideo alias ") + sAlias)) {
				Mci(_T("set ") + sAlias + _T(" time format milliseconds"));
				Mci(_T("setaudio ") + sAlias + _T(" volume to ") + std::to_wstring(VOLUME));
				nLen = std::max<uint64_t>(1, _wtoi64(Query(_T("status ") + sAlias + _T(" length")).c_str()));
			}
			g_mapLength[nPiece] = nLen;
			return nLen > 0;
		}

	}

	void PlayBgm(const tstring& sName, const bool bLoop) {
		if (!g_bEnabled)
			return;
		if (g_bBgmOpen && g_sBgm == sName && IsBgmPlaying())
			return;

		StopBgm();
		if (!Mci(_T("open \"") + PathOf(sName) + _T("\" type mpegvideo alias bgm")))
			return;
		g_bBgmOpen = true;
		g_sBgm = sName;
		Mci(_T("setaudio bgm volume to ") + std::to_wstring(VOLUME));
		Mci(bLoop ? _T("play bgm from 0 repeat") : _T("play bgm from 0"));
	}

	void StopBgm() {
		if (!g_bBgmOpen)
			return;
		Mci(_T("close bgm"));
		g_bBgmOpen = false;
		g_sBgm.clear();
	}

	bool IsBgmPlaying() {
		return g_bBgmOpen && Query(_T("status bgm mode")) == _T("playing");
	}

	bool IsEffectVoiceBusy(const Se se) {
		const Voice& v = g_aVoice[VoiceOf(static_cast<int>(se))];
		return v.nPiece >= 0 && GetTickCount64() < v.tEnd;
	}

	void PlayEffect(const Se se) {
		const int nPiece = static_cast<int>(se);
		if (!g_bEnabled)
			return;
		Voice& v = g_aVoice[VoiceOf(nPiece)];
		// 우선순위: 울리는 것보다 번호가 작으면 못 들어간다
		if (IsEffectVoiceBusy(se) && (nPiece & 0x3F) < (v.nPiece & 0x3F))
			return;
		if (!OpenEffect(nPiece))
			return;
		if (!v.sAlias.empty() && v.sAlias != EffectAlias(nPiece))
			Mci(_T("stop ") + v.sAlias);
		v.nPiece = nPiece;
		v.sAlias = EffectAlias(nPiece);
		v.tEnd = GetTickCount64() + g_mapLength[nPiece];
		Mci(_T("play ") + v.sAlias + _T(" from 0"));
	}

	void StopAll() {
		StopBgm();
		for (Voice& v : g_aVoice) {
			if (!v.sAlias.empty())
				Mci(_T("stop ") + v.sAlias);
			v = Voice{};
		}
	}

	void SetPaused(const bool bPaused) {
		if (g_bBgmOpen)
			Mci(bPaused ? _T("pause bgm") : _T("resume bgm"));
	}

	void SetEnabled(const bool bEnabled) {
		g_bEnabled = bEnabled;
		if (!bEnabled)
			StopAll();
	}

	void Shutdown() {
		StopAll();
		for (const auto& kv : g_mapLength) {
			if (kv.second > 0)
				Mci(_T("close ") + EffectAlias(kv.first));
		}
		g_mapLength.clear();
	}

}
