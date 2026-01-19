#pragma once
#include <windows.h>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <thread>

enum class MacroEventType {
    MouseMove,
    MouseDown,
    MouseUp,
    KeyDown,
    KeyUp
};

struct MacroEvent {
    MacroEventType type;
    long long timeOffsetMs; // Time since start of recording
    int x; // Mouse X or 0
    int y; // Mouse Y or 0
    int buttonOrKey; // VK code or Mouse Button logic (0=Left, 1=Right)
};

class MacroEngine {
public:
    static MacroEngine& GetInstance();

    void StartRecording();
    void StopRecording();
    bool IsRecording() const;

    void PlayMacro(bool loop = false);
    void StopPlayback();
    bool IsPlaying() const;

    void SaveScript(const std::wstring& filename);
    void LoadScript(const std::wstring& filename);

    static void EnsureMacroDir();
    static std::vector<std::wstring> GetMacroNames();

    // Internal hook callbacks
    void OnMouseEvent(int nCode, WPARAM wParam, LPARAM lParam);
    void OnKeyboardEvent(int nCode, WPARAM wParam, LPARAM lParam);

    std::wstring GetCurrentMacroName() const;

private:
    MacroEngine();
    ~MacroEngine();

    void PlayThreadFunc(bool loop);
    // Helpers
    void AddEvent(MacroEventType type, int x, int y, int data);

    std::vector<MacroEvent> m_events;
    std::atomic<bool> m_recording;
    std::atomic<bool> m_playing;
    std::atomic<bool> m_stopPlayback;

    HHOOK m_hMouseHook;
    HHOOK m_hKeyboardHook;
    
    std::thread m_playThread;
    long long m_startTime;
    std::mutex m_mutex;

    std::wstring m_currentMacroName;
};
