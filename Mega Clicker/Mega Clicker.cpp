// Mega Clicker.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Mega Clicker.h"
#include "MainWindow.h"
#include "RecorderWindow.h"
#include "UnitTests.h"

#pragma comment(linker, "/SUBSYSTEM:WINDOWS")

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Run unit tests in Debug builds
#ifdef _DEBUG
    RunUnitTests();
#endif

    // Initialize
    MainWindow_Register(hInstance);
    RecorderWindow_Register(hInstance);

    // Perform application initialization:
    if (!MainWindow_Init(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MEGACLICKER));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}
