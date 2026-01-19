#include "ProfileManager.h"
#include <windows.h>

void ProfileManager::EnsureProfileDir() {
    CreateDirectory(L"profiles", NULL);
}

std::vector<std::wstring> ProfileManager::GetProfileNames() {
    std::vector<std::wstring> names;
    WIN32_FIND_DATA ffd;
    HANDLE hFind = FindFirstFile(L"profiles\\*.ini", &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            std::wstring filename = ffd.cFileName;
            size_t lastindex = filename.find_last_of(L".");
            if (lastindex != std::wstring::npos) {
                names.push_back(filename.substr(0, lastindex));
            }
        } while (FindNextFile(hFind, &ffd) != 0);
        FindClose(hFind);
    }
    return names;
}

void ProfileManager::SaveProfile(const std::wstring& name, const AppConfig& config) {
    wchar_t path[MAX_PATH];
    GetCurrentDirectory(MAX_PATH, path);
    std::wstring fullPath = std::wstring(path) + L"\\profiles\\" + name + L".ini";

    auto WriteInt = [&](const wchar_t* key, int val) {
        WritePrivateProfileString(L"Settings", key, std::to_wstring(val).c_str(), fullPath.c_str());
    };
    auto WriteStr = [&](const wchar_t* key, const std::wstring& val) {
        WritePrivateProfileString(L"Settings", key, val.c_str(), fullPath.c_str());
    };

    WriteInt(L"MouseEnabled", config.mouseEnabled);
    WriteInt(L"KeyboardEnabled", config.keyboardEnabled);
    WriteStr(L"ClickType", config.leftClick ? L"Left" : L"Right");
    WriteStr(L"KeyChar", config.keyChar);
    WriteStr(L"MacroName", config.macroName);
    WriteStr(L"Delay", std::to_wstring(config.delay));
    WriteStr(L"Variance", std::to_wstring(config.variance));
}

AppConfig ProfileManager::LoadProfile(const std::wstring& name) {
    AppConfig config;
    wchar_t path[MAX_PATH];
    GetCurrentDirectory(MAX_PATH, path);
    std::wstring fullPath = std::wstring(path) + L"\\profiles\\" + name + L".ini";

    if (GetFileAttributes(fullPath.c_str()) == INVALID_FILE_ATTRIBUTES) return config;

    wchar_t buf[256];
    GetPrivateProfileString(L"Settings", L"MouseEnabled", L"1", buf, 256, fullPath.c_str());
    config.mouseEnabled = _wtoi(buf) != 0;

    GetPrivateProfileString(L"Settings", L"KeyboardEnabled", L"0", buf, 256, fullPath.c_str());
    config.keyboardEnabled = _wtoi(buf) != 0;

    GetPrivateProfileString(L"Settings", L"ClickType", L"Left", buf, 256, fullPath.c_str());
    config.leftClick = (std::wstring(buf) == L"Left");

    GetPrivateProfileString(L"Settings", L"KeyChar", L"space", buf, 256, fullPath.c_str());
    config.keyChar = buf;

    GetPrivateProfileString(L"Settings", L"MacroName", L"", buf, 256, fullPath.c_str());
    config.macroName = buf;

    GetPrivateProfileString(L"Settings", L"Delay", L"1.0", buf, 256, fullPath.c_str());
    config.delay = _wtof(buf);

    GetPrivateProfileString(L"Settings", L"Variance", L"0.1", buf, 256, fullPath.c_str());
    config.variance = _wtof(buf);

    return config;
}
