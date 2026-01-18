#pragma once
#include "Types.h"
#include <atomic>
#include <thread>
#include <mutex>
#include <windows.h>

class ClickerEngine {
public:
    ClickerEngine();
    ~ClickerEngine();

    void Start();
    void Stop();
    void Toggle();
    bool IsRunning() const;
    void UpdateConfig(const AppConfig& config);

private:
    void WorkerLoop();
    BYTE GetVkCode(const std::wstring& str);

    std::atomic<bool> m_running;
    std::atomic<bool> m_stopThread;
    std::thread m_workerThread;
    
    std::mutex m_configMutex;
    AppConfig m_config;
};
