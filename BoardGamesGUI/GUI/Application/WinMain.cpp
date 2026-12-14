#include "App.h"
#include <objbase.h>

int WINAPI wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE, _In_opt_ PWSTR, _In_ int nCmdShow) {
    SetProcessDPIAware();
    HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    int exitCode = 0;
    {
        // App must be destroyed before CoUninitialize() so D2D/WIC/XAudio2 COM objects release safely
        bv::App app;
        if (app.create(hInstance, nCmdShow)) {
            exitCode = app.run_message_loop();
        }
        else {
            MessageBoxW(nullptr, L"Failed to initialize BoardVerse graphics window.", L"BoardVerse Error", MB_OK | MB_ICONERROR);
            exitCode = 1;
        }
    }

    if (SUCCEEDED(comHr)) {
        CoUninitialize();
    }
    return exitCode;
}
