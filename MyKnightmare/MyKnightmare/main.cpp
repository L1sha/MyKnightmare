#include "stdafx.h"
#include "App.h"

int WINAPI WinMain(const HINSTANCE hInstance, HINSTANCE, LPSTR, const int nCmdShow) {

    auto& app = *App::GetInstance();

    if (!app.Init(hInstance, nCmdShow))
        return -1;

    const int nResult = app.Run();
    app.Shutdown();
    return nResult;
}
