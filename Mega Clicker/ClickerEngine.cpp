#include "ClickerEngine.h"
#include <random>

ClickerEngine::ClickerEngine() : m_running(false), m_stopThread(false) {
    m_workerThread = std::thread(&ClickerEngine::WorkerLoop, this);
}

ClickerEngine::~ClickerEngine() {
    m_stopThread = true;
    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
}

void ClickerEngine::Start() { m_running = true; }
void ClickerEngine::Stop() { m_running = false; }
void ClickerEngine::Toggle() { m_running = !m_running; }
bool ClickerEngine::IsRunning() const { return m_running; }

void ClickerEngine::UpdateConfig(const AppConfig& config) {
    std::lock_guard<std::mutex> lock(m_configMutex);
    m_config = config;
}

BYTE ClickerEngine::GetVkCode(const std::wstring& str) {
    if (str.empty()) return 0;
    if (str.length() == 1) return LOBYTE(VkKeyScanW(str[0]));
    
    // Simple mapping for common keys
    if (_wcsicmp(str.c_str(), L"space") == 0) return VK_SPACE;
    if (_wcsicmp(str.c_str(), L"enter") == 0) return VK_RETURN;
    if (_wcsicmp(str.c_str(), L"tab") == 0) return VK_TAB;
    if (_wcsicmp(str.c_str(), L"esc") == 0) return VK_ESCAPE;
    if (_wcsicmp(str.c_str(), L"escape") == 0) return VK_ESCAPE;
    if (_wcsicmp(str.c_str(), L"backspace") == 0) return VK_BACK;
    if (_wcsicmp(str.c_str(), L"shift") == 0) return VK_SHIFT;
    if (_wcsicmp(str.c_str(), L"ctrl") == 0) return VK_CONTROL;
    if (_wcsicmp(str.c_str(), L"alt") == 0) return VK_MENU;
    if (_wcsicmp(str.c_str(), L"up") == 0) return VK_UP;
    if (_wcsicmp(str.c_str(), L"down") == 0) return VK_DOWN;
    if (_wcsicmp(str.c_str(), L"left") == 0) return VK_LEFT;
    if (_wcsicmp(str.c_str(), L"right") == 0) return VK_RIGHT;

    if (_wcsicmp(str.c_str(), L"insert") == 0) return VK_INSERT;
    if (_wcsicmp(str.c_str(), L"delete") == 0) return VK_DELETE;
    if (_wcsicmp(str.c_str(), L"home") == 0) return VK_HOME;
    if (_wcsicmp(str.c_str(), L"end") == 0) return VK_END;
    if (_wcsicmp(str.c_str(), L"pageup") == 0) return VK_PRIOR;
    if (_wcsicmp(str.c_str(), L"pgup") == 0) return VK_PRIOR;
    if (_wcsicmp(str.c_str(), L"pagedown") == 0) return VK_NEXT;
    if (_wcsicmp(str.c_str(), L"pgdn") == 0) return VK_NEXT;
    
    if (_wcsicmp(str.c_str(), L"f1") == 0) return VK_F1;
    if (_wcsicmp(str.c_str(), L"f2") == 0) return VK_F2;
    if (_wcsicmp(str.c_str(), L"f3") == 0) return VK_F3;
    if (_wcsicmp(str.c_str(), L"f4") == 0) return VK_F4;
    if (_wcsicmp(str.c_str(), L"f5") == 0) return VK_F5;
    if (_wcsicmp(str.c_str(), L"f6") == 0) return VK_F6;
    if (_wcsicmp(str.c_str(), L"f7") == 0) return VK_F7;
    if (_wcsicmp(str.c_str(), L"f8") == 0) return VK_F8;
    if (_wcsicmp(str.c_str(), L"f9") == 0) return VK_F9;
    if (_wcsicmp(str.c_str(), L"f10") == 0) return VK_F10;
    if (_wcsicmp(str.c_str(), L"f11") == 0) return VK_F11;
    if (_wcsicmp(str.c_str(), L"f12") == 0) return VK_F12;

    if (_wcsicmp(str.c_str(), L"capslock") == 0) return VK_CAPITAL;
    if (_wcsicmp(str.c_str(), L"printscreen") == 0) return VK_SNAPSHOT;
    if (_wcsicmp(str.c_str(), L"scrolllock") == 0) return VK_SCROLL;
    if (_wcsicmp(str.c_str(), L"pause") == 0) return VK_PAUSE;
    
    return 0;
}

void ClickerEngine::WorkerLoop() {
    std::mt19937 gen(std::random_device{}());

    while (!m_stopThread) {
        if (m_running) {
            AppConfig cf;
            {
                std::lock_guard<std::mutex> lock(m_configMutex);
                cf = m_config;
            }

            double actualDelay = cf.delay;
            if (cf.variance > 0) {
                std::uniform_real_distribution<> dist(-cf.variance, cf.variance);
                actualDelay += dist(gen);
            }
            if (actualDelay < 0.01) actualDelay = 0.01;

            if (cf.mouseEnabled) {
                INPUT inputs[2] = {};
                DWORD down = cf.leftClick ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN;
                DWORD up = cf.leftClick ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_RIGHTUP;
                inputs[0].type = INPUT_MOUSE; inputs[0].mi.dwFlags = down;
                inputs[1].type = INPUT_MOUSE; inputs[1].mi.dwFlags = up;
                SendInput(2, inputs, sizeof(INPUT));
            }

            if (cf.keyboardEnabled && !cf.keyChar.empty()) {
                BYTE vk = GetVkCode(cf.keyChar);
                if (vk != 0) {
                    INPUT inputs[2] = {};
                    UINT scan = MapVirtualKey(vk, MAPVK_VK_TO_VSC);
                    bool isExtended = (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT || 
                                       vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT || 
                                       vk == VK_INSERT || vk == VK_DELETE);

                    inputs[0].type = INPUT_KEYBOARD; 
                    inputs[0].ki.wVk = vk;
                    inputs[0].ki.wScan = scan;
                    
                    // Use scan code if available for broader compatibility (e.g. games)
                    if (scan > 0) inputs[0].ki.dwFlags |= KEYEVENTF_SCANCODE;
                    if (isExtended) inputs[0].ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;

                    inputs[1] = inputs[0];
                    inputs[1].ki.dwFlags |= KEYEVENTF_KEYUP;
                    
                    SendInput(2, inputs, sizeof(INPUT));
                }
            }
            std::this_thread::sleep_for(std::chrono::duration<double>(actualDelay));
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
    }
}
