#pragma once

// 판을 넘어 유지되는 기록 (하이스코어, 도달 스테이지). 실행 파일 옆 record.txt에 저장하고 타이틀에서 지울 수 있다.
namespace Record {

	void Load();
	void Save();
	void Reset();

	int GetHiScore();
	void SubmitScore(const int nScore);

	// 게임오버 뒤에도 한 번 도달한 스테이지로는 워프할 수 있다
	int GetReachedStage();
	void ReachStage(const int nStageIdx);

}
