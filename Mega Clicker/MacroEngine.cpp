#include "MacroEngine.h"
#include <chrono>
#include <fstream>
#include <filesystem>

// Static hooks
static LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        MacroEngine::GetInstance().OnMouseEvent(nCode, wParam, lParam);
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        MacroEngine::GetInstance().OnKeyboardEvent(nCode, wParam, lParam);
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

MacroEngine& MacroEngine::GetInstance() {
    static MacroEngine instance;
    return instance;
}

MacroEngine::MacroEngine() 
    : m_recording(false)
    , m_playing(false)
    , m_stopPlayback(false)
    , m_hMouseHook(NULL)
    , m_hKeyboardHook(NULL)
    , m_startTime(0)
{
}

MacroEngine::~MacroEngine() {
    StopRecording();
    StopPlayback();
}

void MacroEngine::StartRecording() {
StopPlayback(); // Ensure we are not playing
std::lock_guard<std::mutex> lock(m_mutex);
if (m_recording) return;

    m_events.clear();
    m_startTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    // Install hooks
    m_hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, LowLevelMouseProc, GetModuleHandle(NULL), 0);
    m_hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
    
    m_recording = true;
}

void MacroEngine::StopRecording() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_recording) return;

    if (m_hMouseHook) {
        UnhookWindowsHookEx(m_hMouseHook);
        m_hMouseHook = NULL;
    }
    if (m_hKeyboardHook) {
        UnhookWindowsHookEx(m_hKeyboardHook);
        m_hKeyboardHook = NULL;
    }

    m_recording = false;
}

bool MacroEngine::IsRecording() const {
    return m_recording;
}

void MacroEngine::AddEvent(MacroEventType type, int x, int y, int data) {
    if (!m_recording) return;
    long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();

    MacroEvent evt;
    evt.type = type;
    evt.timeOffsetMs = now - m_startTime;
    evt.x = x;
    evt.y = y;
    evt.buttonOrKey = data;
    
    m_events.push_back(evt);
}

void MacroEngine::OnMouseEvent(int nCode, WPARAM wParam, LPARAM lParam) {
    if (!m_recording) return;
    MSLLHOOKSTRUCT* pMouse = (MSLLHOOKSTRUCT*)lParam;

    if (wParam == WM_MOUSEMOVE) {
        AddEvent(MacroEventType::MouseMove, pMouse->pt.x, pMouse->pt.y, 0);
    }
    else if (wParam == WM_LBUTTONDOWN) {
        AddEvent(MacroEventType::MouseDown, pMouse->pt.x, pMouse->pt.y, 0); // 0 for Left
    }
    else if (wParam == WM_LBUTTONUP) {
        AddEvent(MacroEventType::MouseUp, pMouse->pt.x, pMouse->pt.y, 0);
    }
    else if (wParam == WM_RBUTTONDOWN) {
        AddEvent(MacroEventType::MouseDown, pMouse->pt.x, pMouse->pt.y, 1); // 1 for Right
    }
    else if (wParam == WM_RBUTTONUP) {
        AddEvent(MacroEventType::MouseUp, pMouse->pt.x, pMouse->pt.y, 1);
    }
}

void MacroEngine::OnKeyboardEvent(int nCode, WPARAM wParam, LPARAM lParam) {
    if (!m_recording) return;
    KBDLLHOOKSTRUCT* pKey = (KBDLLHOOKSTRUCT*)lParam;
    
    // Ignore injected packets to prevent infinite loops if we were recording our own playback
    // However, LL hooks flag injected input.
    if (pKey->flags & LLKHF_INJECTED) return; 

    if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
        AddEvent(MacroEventType::KeyDown, 0, 0, pKey->vkCode);
    }
    else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
        AddEvent(MacroEventType::KeyUp, 0, 0, pKey->vkCode);
    }
}

void MacroEngine::PlayMacro(bool loop) {
if (m_recording) return;
if (m_playing) return;
if (m_events.empty()) return;

m_stopPlayback = false;
    m_playing = true;
    m_playThread = std::thread(&MacroEngine::PlayThreadFunc, this, loop);
}

void MacroEngine::StopPlayback() {
    m_stopPlayback = true;
    if (m_playThread.joinable()) {
        m_playThread.join();
    }
    m_playing = false;
}

bool MacroEngine::IsPlaying() const {
    return m_playing;
}

void MacroEngine::PlayThreadFunc(bool loop) {
    do {
        long long startLoop = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();

        for (const auto& evt : m_events) {
            if (m_stopPlayback) break;

            long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            long long elapsed = now - startLoop;
            long long waitTime = evt.timeOffsetMs - elapsed;

            if (waitTime > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(waitTime));
            }

            INPUT input = {};
            if (evt.type == MacroEventType::MouseMove) {
                // Absolute positioning required
                input.type = INPUT_MOUSE;
                input.mi.dx = (evt.x * 65535) / GetSystemMetrics(SM_CXSCREEN);
                input.mi.dy = (evt.y * 65535) / GetSystemMetrics(SM_CYSCREEN);
                input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
                SendInput(1, &input, sizeof(INPUT));
            }
            else if (evt.type == MacroEventType::MouseDown) {
                input.type = INPUT_MOUSE;
                input.mi.dwFlags = (evt.buttonOrKey == 0) ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_RIGHTDOWN;
                SendInput(1, &input, sizeof(INPUT));
            }
            else if (evt.type == MacroEventType::MouseUp) {
                input.type = INPUT_MOUSE;
                input.mi.dwFlags = (evt.buttonOrKey == 0) ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_RIGHTUP;
                SendInput(1, &input, sizeof(INPUT));
            }
            else if (evt.type == MacroEventType::KeyDown) {
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = (WORD)evt.buttonOrKey;
                SendInput(1, &input, sizeof(INPUT));
            }
            else if (evt.type == MacroEventType::KeyUp) {
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = (WORD)evt.buttonOrKey;
                input.ki.dwFlags = KEYEVENTF_KEYUP;
                SendInput(1, &input, sizeof(INPUT));
            }
        }
        
        // Small pause between loops if looping
        if(loop && !m_stopPlayback) std::this_thread::sleep_for(std::chrono::milliseconds(100));

    } while (loop && !m_stopPlayback);

    m_playing = false;
}

void MacroEngine::SaveScript(const std::wstring& filename) {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::ofstream out(filename, std::ios::binary);
    if (!out) throw std::runtime_error("Failed to open file for writing.");

    uint64_t size = (uint64_t)m_events.size();
    out.write((char*)&size, sizeof(size));
    if(size > 0)
        out.write((char*)m_events.data(), size * sizeof(MacroEvent));

    m_currentMacroName = std::filesystem::path(filename).stem().wstring();
}

void MacroEngine::LoadScript(const std::wstring& filename) {
    if (m_recording) throw std::runtime_error("Cannot load macro while recording.");
    StopPlayback(); // Ensure we are not playing
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::error_code ec;
    uintmax_t fileSize = std::filesystem::file_size(filename, ec);
    if (ec) throw std::runtime_error("File not found or inaccessible.");

    if (fileSize < sizeof(uint64_t)) throw std::runtime_error("File too small.");

    std::ifstream in(filename, std::ios::binary);
    if (!in) throw std::runtime_error("Failed to open file for reading.");

    uint64_t count = 0;
    in.read((char*)&count, sizeof(count));

    // Sanity check limits (e.g., 100k events max to prevent bad_alloc on garbage data)
    if (count > 100000) {
        throw std::runtime_error("Macro file contains too many events or is corrupted.");
    }

    // Check if file has enough data
    size_t neededBytes = (size_t)count * sizeof(MacroEvent);
    if (fileSize - sizeof(uint64_t) < neededBytes) {
         throw std::runtime_error("Macro file size mismatch. Corrupted file?");
    }

    m_events.resize((size_t)count);
    if(count > 0)
        in.read((char*)m_events.data(), neededBytes);

    m_currentMacroName = std::filesystem::path(filename).stem().wstring();
}

std::wstring MacroEngine::GetCurrentMacroName() const {
    return m_currentMacroName;
}

void MacroEngine::EnsureMacroDir() {
    CreateDirectory(L"macros", NULL);
}

std::vector<std::wstring> MacroEngine::GetMacroNames() {
    std::vector<std::wstring> names;
    WIN32_FIND_DATA ffd;
    HANDLE hFind = FindFirstFile(L"macros\\*.mcs", &ffd);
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
