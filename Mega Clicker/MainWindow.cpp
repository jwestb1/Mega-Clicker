#include "framework.h"
#include "MainWindow.h"
#include "Resource.h"
#include "ClickerEngine.h"
#include "ProfileManager.h"
#include "MacroEngine.h"
#include "RecorderWindow.h"
#include <string>
#include <vector>

#define MAX_LOADSTRING 100

// Control IDs
#define IDC_COMBO_PROFILE 2001
#define IDC_BTN_SAVE      2002
#define IDC_BTN_REFRESH   2003
#define IDC_CHK_MOUSE     2004
#define IDC_RADIO_LEFT    2005
#define IDC_RADIO_RIGHT   2006
#define IDC_CHK_KEYBOARD  2007
#define IDC_EDIT_KEY      2008
#define IDC_EDIT_DELAY    2009
#define IDC_EDIT_VARIANCE 2010
#define IDC_STATIC_STATUS 2011
#define HOTKEY_ID         1

// Global Variables specific to this module
static WCHAR szTitle[MAX_LOADSTRING];                  
static WCHAR szWindowClass[MAX_LOADSTRING];            
static ClickerEngine g_engine;
static HINSTANCE g_hInst;

// Forward declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);
void UpdateConfigFromUI(HWND hWnd);
void RefreshProfiles(HWND hCombo);
void SaveProfile(HWND hWnd);
void LoadProfile(HWND hWnd);

void MainWindow_Register(HINSTANCE hInstance) {
    g_hInst = hInstance;
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MEGACLICKER, szWindowClass, MAX_LOADSTRING);

    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MEGACLICKER));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW); 
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MEGACLICKER);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    RegisterClassExW(&wcex);
}

BOOL MainWindow_Init(HINSTANCE hInstance, int nCmdShow) {
   HWND hWnd = CreateWindowW(szWindowClass, L"Mega Clicker - Profiles", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
      CW_USEDEFAULT, 0, 370, 600, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    static HFONT hFont = nullptr;
    static HFONT hFontBold = nullptr;

    switch (message)
    {
    case WM_CREATE:
        {
            RegisterHotKey(hWnd, HOTKEY_ID, 0, VK_F6);

            hFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            hFontBold = CreateFont(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 
                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            int x = 10, y = 10, w = 330;

            // Profiles
            HWND hGroupProps = CreateWindow(L"BUTTON", L"Profiles", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, x, y, w, 80, hWnd, NULL, g_hInst, NULL);
            SendMessage(hGroupProps, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hCombo = CreateWindow(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL, x + 10, y + 25, 140, 200, hWnd, (HMENU)IDC_COMBO_PROFILE, g_hInst, NULL);
            SendMessage(hCombo, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hBtnSave = CreateWindow(L"BUTTON", L"Save", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x + 160, y + 25, 70, 25, hWnd, (HMENU)IDC_BTN_SAVE, g_hInst, NULL);
            SendMessage(hBtnSave, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hBtnRefresh = CreateWindow(L"BUTTON", L"Refresh", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x + 240, y + 25, 70, 25, hWnd, (HMENU)IDC_BTN_REFRESH, g_hInst, NULL);
            SendMessage(hBtnRefresh, WM_SETFONT, (WPARAM)hFont, TRUE);

            RefreshProfiles(hCombo);

            y += 90;

            // Mouse Options
            HWND hGroupMouse = CreateWindow(L"BUTTON", L"Mouse Options", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, x, y, w, 90, hWnd, NULL, g_hInst, NULL);
            SendMessage(hGroupMouse, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hChkMouse = CreateWindow(L"BUTTON", L"Enable Mouse Clicker", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x + 10, y + 25, 150, 20, hWnd, (HMENU)IDC_CHK_MOUSE, g_hInst, NULL);
            SendMessage(hChkMouse, WM_SETFONT, (WPARAM)hFont, TRUE);
            CheckDlgButton(hWnd, IDC_CHK_MOUSE, BST_CHECKED);

            HWND hRadioLeft = CreateWindow(L"BUTTON", L"Left Click", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, x + 20, y + 55, 100, 20, hWnd, (HMENU)IDC_RADIO_LEFT, g_hInst, NULL);
            SendMessage(hRadioLeft, WM_SETFONT, (WPARAM)hFont, TRUE);
            CheckRadioButton(hWnd, IDC_RADIO_LEFT, IDC_RADIO_RIGHT, IDC_RADIO_LEFT);

            HWND hRadioRight = CreateWindow(L"BUTTON", L"Right Click", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, x + 130, y + 55, 100, 20, hWnd, (HMENU)IDC_RADIO_RIGHT, g_hInst, NULL);
            SendMessage(hRadioRight, WM_SETFONT, (WPARAM)hFont, TRUE);

            y += 100;

            // Keyboard Options
            HWND hGroupKey = CreateWindow(L"BUTTON", L"Keyboard Options", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, x, y, w, 90, hWnd, NULL, g_hInst, NULL);
            SendMessage(hGroupKey, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hChkKey = CreateWindow(L"BUTTON", L"Enable Keyboard Presser", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x + 10, y + 25, 200, 20, hWnd, (HMENU)IDC_CHK_KEYBOARD, g_hInst, NULL);
            SendMessage(hChkKey, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hLblKey = CreateWindow(L"STATIC", L"Key to press:", WS_CHILD | WS_VISIBLE, x + 10, y + 55, 80, 20, hWnd, NULL, g_hInst, NULL);
            SendMessage(hLblKey, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hEditKey = CreateWindow(L"EDIT", L"space", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, x + 95, y + 52, 60, 20, hWnd, (HMENU)IDC_EDIT_KEY, g_hInst, NULL);
            SendMessage(hEditKey, WM_SETFONT, (WPARAM)hFont, TRUE);
            
            HWND hLblHelpK = CreateWindow(L"STATIC", L"(char/space)", WS_CHILD | WS_VISIBLE, x + 160, y + 55, 80, 20, hWnd, NULL, g_hInst, NULL);
            SendMessage(hLblHelpK, WM_SETFONT, (WPARAM)hFont, TRUE);

            y += 100;

            // Timing
            HWND hGroupTime = CreateWindow(L"BUTTON", L"Timing Settings", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, x, y, w, 90, hWnd, NULL, g_hInst, NULL);
            SendMessage(hGroupTime, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hLblDelay = CreateWindow(L"STATIC", L"Delay (s):", WS_CHILD | WS_VISIBLE, x + 10, y + 25, 80, 20, hWnd, NULL, g_hInst, NULL);
            SendMessage(hLblDelay, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hEditDelay = CreateWindow(L"EDIT", L"1.0", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, x + 95, y + 22, 100, 20, hWnd, (HMENU)IDC_EDIT_DELAY, g_hInst, NULL);
            SendMessage(hEditDelay, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hLblVar = CreateWindow(L"STATIC", L"Variance (s):", WS_CHILD | WS_VISIBLE, x + 10, y + 55, 80, 20, hWnd, NULL, g_hInst, NULL);
            SendMessage(hLblVar, WM_SETFONT, (WPARAM)hFont, TRUE);

            HWND hEditVar = CreateWindow(L"EDIT", L"0.1", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, x + 95, y + 52, 100, 20, hWnd, (HMENU)IDC_EDIT_VARIANCE, g_hInst, NULL);
            SendMessage(hEditVar, WM_SETFONT, (WPARAM)hFont, TRUE);

            y += 100;

            // Status
            HWND hStatus = CreateWindow(L"STATIC", L"Status: STOPPED", WS_CHILD | WS_VISIBLE | SS_CENTER, x, y, w, 30, hWnd, (HMENU)IDC_STATIC_STATUS, g_hInst, NULL);
            SendMessage(hStatus, WM_SETFONT, (WPARAM)hFontBold, TRUE);

            HWND hLblF6 = CreateWindow(L"STATIC", L"Press F6 to Start/Stop", WS_CHILD | WS_VISIBLE | SS_CENTER, x, y + 35, w, 20, hWnd, NULL, g_hInst, NULL);
            SendMessage(hLblF6, WM_SETFONT, (WPARAM)hFont, TRUE);

            // New Button for Recorder
            HWND hBtnRec = CreateWindow(L"BUTTON", L"Open Macro Recorder", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, x, y + 60, w, 30, hWnd, (HMENU)IDC_BTN_RECORDER_OPEN, g_hInst, NULL);
            SendMessage(hBtnRec, WM_SETFONT, (WPARAM)hFont, TRUE);

            UpdateConfigFromUI(hWnd);
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            int code = HIWORD(wParam);

            switch (wmId)
            {
            case IDC_BTN_RECORDER_OPEN:
                RecorderWindow_Open(g_hInst, hWnd);
                break;
            case IDC_BTN_REFRESH:
                RefreshProfiles(GetDlgItem(hWnd, IDC_COMBO_PROFILE));
                break;
            case IDC_BTN_SAVE:
                SaveProfile(hWnd);
                break;
            case IDC_COMBO_PROFILE:
                if (code == CBN_SELCHANGE) LoadProfile(hWnd);
                break;
            case IDC_CHK_MOUSE:
            case IDC_RADIO_LEFT:
            case IDC_RADIO_RIGHT:
            case IDC_CHK_KEYBOARD:
                UpdateConfigFromUI(hWnd);
                break;
            case IDM_ABOUT:
                DialogBox(g_hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_EXIT:
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdcStatic = (HDC)wParam;
            SetBkMode(hdcStatic, TRANSPARENT);
            return (LRESULT)GetStockObject(WHITE_BRUSH);
        }
        break;

    case WM_HOTKEY:
        if (wParam == HOTKEY_ID) {
            g_engine.Toggle();
            SetWindowText(GetDlgItem(hWnd, IDC_STATIC_STATUS), g_engine.IsRunning() ? L"Status: RUNNING" : L"Status: STOPPED");
            InvalidateRect(GetDlgItem(hWnd, IDC_STATIC_STATUS), NULL, TRUE);
        }
        break;

    case WM_DESTROY:
        UnregisterHotKey(hWnd, HOTKEY_ID);
        DeleteObject(hFont);
        DeleteObject(hFontBold);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}


void UpdateConfigFromUI(HWND hWnd) {
    AppConfig config;
    config.mouseEnabled = IsDlgButtonChecked(hWnd, IDC_CHK_MOUSE) == BST_CHECKED;
    config.keyboardEnabled = IsDlgButtonChecked(hWnd, IDC_CHK_KEYBOARD) == BST_CHECKED;
    config.leftClick = IsDlgButtonChecked(hWnd, IDC_RADIO_LEFT) == BST_CHECKED;
    
    wchar_t buf[256];
    GetDlgItemText(hWnd, IDC_EDIT_KEY, buf, 256);
    config.keyChar = buf;

    GetDlgItemText(hWnd, IDC_EDIT_DELAY, buf, 256);
    config.delay = _wtof(buf);

    GetDlgItemText(hWnd, IDC_EDIT_VARIANCE, buf, 256);
    config.variance = _wtof(buf);

    g_engine.UpdateConfig(config);
}

void RefreshProfiles(HWND hCombo) {
    SendMessage(hCombo, CB_RESETCONTENT, 0, 0);
    ProfileManager::EnsureProfileDir();
    auto names = ProfileManager::GetProfileNames();
    for (const auto& name : names) {
        SendMessage(hCombo, CB_ADDSTRING, 0, (LPARAM)name.c_str());
    }
}

void SaveProfile(HWND hWnd) {
    wchar_t name[256];
    GetDlgItemText(hWnd, IDC_COMBO_PROFILE, name, 256);
    if (wcslen(name) == 0) return;

    AppConfig config;
    config.mouseEnabled = IsDlgButtonChecked(hWnd, IDC_CHK_MOUSE) == BST_CHECKED;
    config.keyboardEnabled = IsDlgButtonChecked(hWnd, IDC_CHK_KEYBOARD) == BST_CHECKED;
    config.leftClick = IsDlgButtonChecked(hWnd, IDC_RADIO_LEFT) == BST_CHECKED;
    
    wchar_t buf[256];
    GetDlgItemText(hWnd, IDC_EDIT_KEY, buf, 256);
    config.keyChar = buf;
    GetDlgItemText(hWnd, IDC_EDIT_DELAY, buf, 256);
    config.delay = _wtof(buf);
    GetDlgItemText(hWnd, IDC_EDIT_VARIANCE, buf, 256);
    config.variance = _wtof(buf);

    config.macroName = MacroEngine::GetInstance().GetCurrentMacroName();

    ProfileManager::SaveProfile(name, config);
    MessageBox(hWnd, L"Profile Saved!", L"Success", MB_OK);
    RefreshProfiles(GetDlgItem(hWnd, IDC_COMBO_PROFILE));
    int idx = SendMessage(GetDlgItem(hWnd, IDC_COMBO_PROFILE), CB_FINDSTRINGEXACT, -1, (LPARAM)name);
    SendMessage(GetDlgItem(hWnd, IDC_COMBO_PROFILE), CB_SETCURSEL, idx, 0);
}

void LoadProfile(HWND hWnd) {
    wchar_t name[256];
    GetDlgItemText(hWnd, IDC_COMBO_PROFILE, name, 256);
    if (wcslen(name) == 0) return;

    AppConfig config = ProfileManager::LoadProfile(name);

    CheckDlgButton(hWnd, IDC_CHK_MOUSE, config.mouseEnabled ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(hWnd, IDC_CHK_KEYBOARD, config.keyboardEnabled ? BST_CHECKED : BST_UNCHECKED);
    if (config.leftClick) CheckRadioButton(hWnd, IDC_RADIO_LEFT, IDC_RADIO_RIGHT, IDC_RADIO_LEFT);
    else CheckRadioButton(hWnd, IDC_RADIO_LEFT, IDC_RADIO_RIGHT, IDC_RADIO_RIGHT);

    SetDlgItemText(hWnd, IDC_EDIT_KEY, config.keyChar.c_str());
    SetDlgItemText(hWnd, IDC_EDIT_DELAY, std::to_wstring(config.delay).c_str());
    SetDlgItemText(hWnd, IDC_EDIT_VARIANCE, std::to_wstring(config.variance).c_str());

    if (!config.macroName.empty()) {
        wchar_t path[MAX_PATH];
        GetCurrentDirectory(MAX_PATH, path);
        std::wstring macroPath = std::wstring(path) + L"\\macros\\" + config.macroName + L".mcs";
        try {
            MacroEngine::GetInstance().LoadScript(macroPath);
        } catch (...) {
            // Silently fail or log? For now we ignore as showing message boxes 
            // during profile switching can be annoying if file is missing.
        }
    }

    UpdateConfigFromUI(hWnd);
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
