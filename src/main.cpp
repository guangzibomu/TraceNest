#include "tracenest/ui/MainWindow.h"

#include <windows.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand)
{
    tracenest::ui::MainWindow window;

    if (!window.create(instance, showCommand)) {
        MessageBoxW(nullptr, L"TraceNest failed to start.", L"TraceNest", MB_ICONERROR | MB_OK);
        return 1;
    }

    return window.runMessageLoop();
}
