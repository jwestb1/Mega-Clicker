#pragma once
#include "Types.h"
#include <string>
#include <vector>

class ProfileManager {
public:
    static void EnsureProfileDir();
    static std::vector<std::wstring> GetProfileNames();
    static void SaveProfile(const std::wstring& name, const AppConfig& config);
    static AppConfig LoadProfile(const std::wstring& name);
};
