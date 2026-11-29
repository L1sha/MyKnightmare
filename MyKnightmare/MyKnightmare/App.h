#pragma once

namespace State {
	class BaseState;
}

class App : public Singleton<App> {
    MAKE_SINGLETON(App)

public:
    bool Init(const HINSTANCE hInstance, const int nCmdShow);
    int Run();
    void Shutdown();

    void ChangeState(State::BaseState* pNextState, void* pParam = nullptr);
    void SaveScreenshot();

private:
    static constexpr LONG WINDOW_STYLE = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    HWND m_hwnd = NULL;
    State::BaseState* m_pState = nullptr;

    static LRESULT CALLBACK WndProc(const HWND hwnd, const UINT msg, const WPARAM wParam, const LPARAM lParam);
};
