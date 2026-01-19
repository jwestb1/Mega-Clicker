#include "RecorderWindow.h"
#include "MacroEngine.h"
#include "Resource.h"
#include <commdlg.h>
#include <string>
#include <vector>
#include <stdexcept>

#define MAX_LOADSTRING 100
#define HOTKEY_REC_START_ID 200
#define HOTKEY_REC_STOP_ID 201

static WCHAR szRecWindowClass[MAX_LOADSTRING] = L"MegaClickerRecorder";
static WCHAR szRecTitle[MAX_LOADSTRING] = L"Macro Recorder";
static HINSTANCE g_hRecInst = nullptr;
static HWND g_hRecWnd = nullptr;

LRESULT CALLBACK RecorderWndProc(HWND, UINT, WPARAM, LPARAM);

void RecorderWindow_Register(HINSTANCE hInstance) {
    g_hRecInst = hInstance;

    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = RecorderWndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MEGACLICKER));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW); 
    wcex.lpszMenuName   = nullptr;
    wcex.lpszClassName  = szRecWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    RegisterClassExW(&wcex);
}

void RecorderWindow_Open(HINSTANCE hInstance, HWND hParent) {
    if (g_hRecWnd) {
        ShowWindow(g_hRecWnd, SW_SHOW);
        SetForegroundWindow(g_hRecWnd);
        return;
    }

    g_hRecWnd = CreateWindowW(szRecWindowClass, szRecTitle, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, 0, 300, 250, hParent, nullptr, hInstance, nullptr);

    if (g_hRecWnd) {
        ShowWindow(g_hRecWnd, SW_SHOW);
        UpdateWindow(g_hRecWnd);
    }
}

void UpdateRecorderStatus(HWND hWnd, const std::wstring& status) {
    SetDlgItemText(hWnd, IDC_STATIC_REC_STATUS, status.c_str());
}

void RefreshMacroList(HWND hCombo) {
    SendMessage(hCombo, CB_RESETCONTENT, 0, 0);
    std::vector<std::wstring> names = MacroEngine::GetMacroNames();
    for (const auto& name : names) {
        SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)name.c_str());
    }
}

LRESULT CALLBACK RecorderWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static HFONT hFont = nullptr;

    switch (message) {
    case WM_CREATE:
        {
            RegisterHotKey(hWnd, HOTKEY_REC_START_ID, 0, VK_F8);
            RegisterHotKey(hWnd, HOTKEY_REC_STOP_ID, 0, VK_F9);

            hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            // Ensure directory exists
            MacroEngine::EnsureMacroDir();

            int x = 10, y = 10;

            CreateWindow(L"BUTTON", L"Record (F8)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_START, g_hRecInst, NULL);
            CreateWindow(L"BUTTON", L"Stop (F9)", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x + 110, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_STOP, g_hRecInst, NULL);
            
            y += 40;
            CreateWindow(L"BUTTON", L"Play", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_PLAY, g_hRecInst, NULL);
            CreateWindow(L"BUTTON", L"Stop Play", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x + 110, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_ABORT, g_hRecInst, NULL);
            CreateWindow(L"BUTTON", L"Loop", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x + 220, y + 5, 60, 20, hWnd, (HMENU)IDC_CHK_REC_LOOP, g_hRecInst, NULL);

            y += 40;
            HWND hCombo = CreateWindow(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL, x, y, 150, 200, hWnd, (HMENU)IDC_COMBO_MACRO_LIST, g_hRecInst, NULL);
            RefreshMacroList(hCombo);

            y += 30;
            CreateWindow(L"BUTTON", L"Save Macro", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_SAVE, g_hRecInst, NULL);
            CreateWindow(L"BUTTON", L"Load Macro", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x + 110, y, 100, 30, hWnd, (HMENU)IDC_BTN_REC_LOAD, g_hRecInst, NULL);

            y += 40;
            CreateWindow(L"STATIC", L"Ready (F8: Rec, F9: Stop)", WS_CHILD | WS_VISIBLE, x, y, 260, 20, hWnd, (HMENU)IDC_STATIC_REC_STATUS, g_hRecInst, NULL);

            // Apply fonts
            EnumChildWindows(hWnd, [](HWND hChild, LPARAM lParam) -> BOOL {
                SendMessage(hChild, WM_SETFONT, (WPARAM)lParam, TRUE);
                return TRUE;
            }, (LPARAM)hFont);
        }
        break;

    case WM_HOTKEY:
        if (wParam == HOTKEY_REC_START_ID) {
             SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_REC_START, 0), 0);
        } else if (wParam == HOTKEY_REC_STOP_ID) {
             SendMessage(hWnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_REC_STOP, 0), 0);
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId) {
            case IDC_BTN_REC_START:
                MacroEngine::GetInstance().StartRecording();
                UpdateRecorderStatus(hWnd, L"Recording... Press Stop when done.");
                break;

            case IDC_BTN_REC_STOP:
                MacroEngine::GetInstance().StopRecording();
                UpdateRecorderStatus(hWnd, L"Recording Stopped. Press Play to test.");
                break;

            case IDC_BTN_REC_PLAY:
                {
                    bool loop = (IsDlgButtonChecked(hWnd, IDC_CHK_REC_LOOP) == BST_CHECKED);
                    MacroEngine::GetInstance().PlayMacro(loop);
                    UpdateRecorderStatus(hWnd, L"Playing...");
                }
                break;

            case IDC_BTN_REC_ABORT:
                 MacroEngine::GetInstance().StopPlayback();
                 UpdateRecorderStatus(hWnd, L"Playback Stopped.");
                 break;

            case IDC_BTN_REC_SAVE:
                {
                    wchar_t buf[256];
                    GetDlgItemText(hWnd, IDC_COMBO_MACRO_LIST, buf, 256);
                    std::wstring name = buf;
                    if (!name.empty()) {
                         // Build path
                         wchar_t path[MAX_PATH];
                         GetCurrentDirectory(MAX_PATH, path);
                         std::wstring fullPath = std::wstring(path) + L"\\macros\\" + name + L".mcs";
                         
                         try {
                             MacroEngine::GetInstance().SaveScript(fullPath);
                             UpdateRecorderStatus(hWnd, L"Macro Saved.");
                             RefreshMacroList(GetDlgItem(hWnd, IDC_COMBO_MACRO_LIST));
                         }
                         catch (const std::exception& e) {
                             std::string err = e.what();
                             std::wstring werr(err.begin(), err.end());
                             UpdateRecorderStatus(hWnd, L"Error saving: " + werr);
                         }
                    } else {
                        UpdateRecorderStatus(hWnd, L"Please enter a macro name.");
                    }
                }
                break;

            case IDC_BTN_REC_LOAD:
                {
                    wchar_t buf[256];
                    GetDlgItemText(hWnd, IDC_COMBO_MACRO_LIST, buf, 256);
                    std::wstring name = buf;
                    if (!name.empty()) {
                         wchar_t path[MAX_PATH];
                         GetCurrentDirectory(MAX_PATH, path);
                         std::wstring fullPath = std::wstring(path) + L"\\macros\\" + name + L".mcs";

                         try {
                            MacroEngine::GetInstance().LoadScript(fullPath);
                            UpdateRecorderStatus(hWnd, L"Macro Loaded.");
                         }
                         catch (const std::exception& e) {
                            std::string err = e.what();
                            // Basic conversion to wstring for display
                            std::wstring werr(err.begin(), err.end());
                            UpdateRecorderStatus(hWnd, L"Error: " + werr);
                         }
                         catch (...) {
                            UpdateRecorderStatus(hWnd, L"Failed to load macro.");
                         }
                    } else {
                        UpdateRecorderStatus(hWnd, L"Please select a macro.");
                    }
                }
                break;

            case IDC_CHK_REC_LOOP:
                break;
            }
        }
        break;

    case WM_CLOSE:
        g_hRecWnd = nullptr; // Reset the handle so we can reopen it later
        DestroyWindow(hWnd);
        break;

    case WM_DESTROY:
        UnregisterHotKey(hWnd, HOTKEY_REC_START_ID);
        UnregisterHotKey(hWnd, HOTKEY_REC_STOP_ID);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
