#pragma once

// bgm과 효과음을 MCI로 재생
namespace Sound {

	void Shutdown();

	void PlayBgm(const tstring& sName, const bool bLoop = true);
	void StopBgm();
	bool IsBgmPlaying();

	void PlayEffect(const Se se);
	bool IsEffectVoiceBusy(const Se se);

	void StopAll();

	void SetPaused(const bool bPaused);
	void SetEnabled(const bool bEnabled);

}
