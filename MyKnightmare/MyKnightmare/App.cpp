#include "stdafx.h"
#include "App.h"
#include "State_Title.h"
#include "Sprites.h"
#include "Paths.h"
#include "State_Game.h"
#include "State_Replay.h"
#include "Record.h"
#include "KnightmareGame.h"
#include "Sound.h"

#pragma comment(lib, "ole32.lib")

bool App::Init(const HINSTANCE hInstance, const int nCmdShow) {

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASS wc{};
    wc.lpfnWndProc = App::WndProc;
    wc.hInstance = hInstance;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = _T("MyKnightmareClass");
    if (!RegisterClass(&wc))
        return false;

    m_hwnd = CreateWindow(
        _T("MyKnightmareClass"),
        _T("MyKnightmare"),
        WINDOW_STYLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        GAME_LOGICAL_W * GAME_SCALE, GAME_LOGICAL_H * GAME_SCALE,
        NULL,
        NULL,
        hInstance,
        NULL
    );
    if (!m_hwnd)
        return false;

    if (!Render::Init(m_hwnd))
        return false;
    Render::SetLogicalSize(GAME_LOGICAL_W, GAME_LOGICAL_H, GAME_SCALE);
    Sprites::Init();

    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);

    Record::Load();
    m_pState = State::TitleState::GetInstance();
    m_pState->OnEnter();

    return true;
}

void App::Shutdown() {
    Sound::Shutdown();
    Render::Shutdown();
    CoUninitialize();
}

int App::Run() {
    MSG msg{};
    bool bQuit = false;

    while (!bQuit) {
        // 1ms 대기하도록
        MsgWaitForMultipleObjects(0, NULL, FALSE, 1, QS_ALLINPUT);

        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                bQuit = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (bQuit)
            break;

        if (m_pState)
            m_pState->Update();
        if (Render::BeginFrame(COLOR_BG)) {
            if (m_pState)
                m_pState->Draw();
            Render::EndFrame();
        }
    }

    return (int)msg.wParam;
}

LRESULT CALLBACK App::WndProc(const HWND hwnd, const UINT msg, const WPARAM wParam, const LPARAM lParam) {

    App& app = *App::GetInstance();

    switch (msg) {
    case WM_KEYDOWN:
        if (wParam == VK_F12) {
            if ((lParam & 0x40000000) == 0)
                app.SaveScreenshot();
            return 0;
        }
        if (app.m_pState) {
            const bool bRepeat = ((lParam & 0x40000000) != 0);
            app.m_pState->OnKeyDown(wParam, bRepeat);
        }
        return 0;
    case WM_KEYUP:
        if (app.m_pState)
            app.m_pState->OnKeyUp(wParam);
        return 0;
    case WM_MOUSEMOVE:
        if (app.m_pState)
            app.m_pState->OnMouseMove(Render::ClientToLogical(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)));
        return 0;
    case WM_LBUTTONDOWN:
        if (app.m_pState)
            app.m_pState->OnLButtonDown(Render::ClientToLogical(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)));
        return 0;
    case WM_LBUTTONUP:
        if (app.m_pState)
            app.m_pState->OnLButtonUp(Render::ClientToLogical(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)));
        return 0;
    case WM_RBUTTONDOWN:
        if (app.m_pState)
            app.m_pState->OnRButtonDown(Render::ClientToLogical(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)));
        return 0;
    case WM_KILLFOCUS:
        // 포커스를 잃으면 WM_KEYUP이 오지 않아 키가 눌린 채로 남는다
        if (app.m_pState)
            app.m_pState->OnFocusLost();
        return 0;
    case WM_CAPTURECHANGED:
        if (app.m_pState)
            app.m_pState->OnCaptureLost();
        return 0;
    case WM_SYSCOMMAND:
        // ALT 단독 입력은 메뉴 모달 루프로 들어가서 메시지 펌프를 멈춰버린다. 메뉴가 없으므로 그냥 무시
        if ((wParam & 0xFFF0) == SC_KEYMENU)
            return 0;
        break;
    case WM_ERASEBKGND:
        return 0;
    case WM_PAINT: {
        // 렌더는 Run()에서 한다. 여기서는 무효 영역만 해제
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        if (app.m_pState)
            app.m_pState->OnExit();
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void App::SaveScreenshot() {
    // 실행 파일 옆 screenshots 폴더에 시각 이름으로 저장 (실제 저장은 다음 프레임 EndFrame에서)
    const fs::path dir = Path::GetScreenshotDir();
    std::error_code ec;
    fs::create_directories(dir, ec);

    const time_t tRaw = time(nullptr);
    tm stTime{};
    localtime_s(&stTime, &tRaw);

    TCHAR sName[64];
    _stprintf_s(sName, 64, _T("%02d%02d%02d_%02d%02d%02d_%03d.png"),
        stTime.tm_year % 100, stTime.tm_mon + 1, stTime.tm_mday,
        stTime.tm_hour, stTime.tm_min, stTime.tm_sec, static_cast<int>(GetTickCount64() % 1000));
    Render::RequestScreenshot(dir / sName);
}

void App::ChangeState(State::BaseState* pNextState, void* pParam) {
    if (m_pState)
        m_pState->OnExit();

    m_pState = pNextState;

    if (m_pState)
        m_pState->OnEnter(pParam);
}
