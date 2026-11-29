#pragma once

#include "App.h"

namespace State {

	class BaseState {
	public:
		virtual ~BaseState() = default;
		virtual void OnEnter(void* pParam = nullptr) {}
		virtual void OnExit() {}
		virtual void OnKeyDown(const WPARAM wParam, const bool bRepeat) {}
		virtual void OnKeyUp(const WPARAM wParam) {}
		virtual void OnMouseMove(const Render::Point pt) {}
		virtual void OnLButtonDown(const Render::Point pt) {}
		virtual void OnLButtonUp(const Render::Point pt) {}
		virtual void OnRButtonDown(const Render::Point pt) {}
		virtual void OnCaptureLost() {}
		virtual void OnFocusLost() {}
		virtual void Update() {}
		virtual void Draw() {}

	protected:
		BaseState() = default;
		static void ChangeState(BaseState* pNextState, void* pParam = nullptr) {
			App::GetInstance()->ChangeState(pNextState, pParam);
		}
	};

}
