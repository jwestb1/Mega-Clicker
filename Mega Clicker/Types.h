#pragma once
#include <string>

struct AppConfig {
    bool mouseEnabled = true;
    bool keyboardEnabled = false;
    bool leftClick = true;
    std::wstring keyChar = L" ";
    std::wstring macroName = L"";
    double delay = 1.0;
    double variance = 0.1;
};
