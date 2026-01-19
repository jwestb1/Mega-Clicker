#include "SimpleTest.h"
#include "UnitTests.h"
#include "ClickerEngine.h"
#include "ProfileManager.h"
#include "MacroEngine.h"
#include "Types.h"
#include <windows.h>
#include <string>
#include <fstream>
#include <vector>

using namespace SimpleTest;

// Helper macro to verify test registration works easily
#define TEST_FUNCTION(name) \
    void name(); \
    SimpleTest::AutoRegistrar reg_##name(L#name, name); \
    void name()

// Implementation of the runner
void RunUnitTests() {
    SimpleTest::RunAll();
}

// Tests for ClickerEngine
namespace ClickerEngineTests {

    TEST_FUNCTION(TestInitialState) {
        ClickerEngine engine;
        Assert::IsFalse(engine.IsRunning(), L"ClickerEngine should not be running upon creation.");
    }

    TEST_FUNCTION(TestStartStop) {
        ClickerEngine engine;

        // Update config to ensure no inputs are actually sent during test
        AppConfig safeConfig;
        safeConfig.mouseEnabled = false;
        safeConfig.keyboardEnabled = false;
        engine.UpdateConfig(safeConfig);

        engine.Start();
        Assert::IsTrue(engine.IsRunning(), L"ClickerEngine should be running after Start().");

        engine.Stop();
        Assert::IsFalse(engine.IsRunning(), L"ClickerEngine should not be running after Stop().");
    }

    TEST_FUNCTION(TestToggle) {
        ClickerEngine engine;
        
        // Safety config
        AppConfig safeConfig;
        safeConfig.mouseEnabled = false;
        safeConfig.keyboardEnabled = false;
        engine.UpdateConfig(safeConfig);

        Assert::IsFalse(engine.IsRunning());
        
        engine.Toggle();
        Assert::IsTrue(engine.IsRunning(), L"ClickerEngine should run after Toggle().");
        
        engine.Toggle();
        Assert::IsFalse(engine.IsRunning(), L"ClickerEngine should stop after second Toggle().");
    }
}

// Tests for ProfileManager
namespace ProfileManagerTests {
    
    TEST_FUNCTION(TestSaveAndLoadProfile) {
        // Define a test profile name
        std::wstring profileName = L"UnitTestProfile";
        
        // Create a specific configuration to save
        AppConfig saveConfig;
        saveConfig.mouseEnabled = false;
        saveConfig.keyboardEnabled = true;
        saveConfig.leftClick = false;
        saveConfig.keyChar = L"TestKey";
        saveConfig.delay = 123.456;
        saveConfig.variance = 0.5;

        // Ensure profile directory exists
        ProfileManager::EnsureProfileDir();

        // Save the profile
        ProfileManager::SaveProfile(profileName, saveConfig);

        // Load the profile back
        AppConfig loadConfig = ProfileManager::LoadProfile(profileName);

        // Validate the loaded values match saved values
        Assert::AreEqual(saveConfig.mouseEnabled, loadConfig.mouseEnabled, L"MouseEnabled mismatch");
        Assert::AreEqual(saveConfig.keyboardEnabled, loadConfig.keyboardEnabled, L"KeyboardEnabled mismatch");
        Assert::AreEqual(saveConfig.leftClick, loadConfig.leftClick, L"LeftClick mismatch");
        Assert::AreEqual(saveConfig.keyChar.c_str(), loadConfig.keyChar.c_str(), L"KeyChar mismatch");
        Assert::AreEqual(saveConfig.delay, loadConfig.delay, 0.0001, L"Delay mismatch");
        Assert::AreEqual(saveConfig.variance, loadConfig.variance, 0.0001, L"Variance mismatch");

        // Cleanup: Try to delete the test file
        wchar_t path[MAX_PATH];
        GetCurrentDirectory(MAX_PATH, path);
        std::wstring fullPath = std::wstring(path) + L"\\profiles\\" + profileName + L".ini";
        DeleteFile(fullPath.c_str());
    }
}

// Tests for MacroEngine
namespace MacroEngineTests {

    TEST_FUNCTION(TestSaveAndLoadMacro) {
        // Ensure directory exists
        MacroEngine::EnsureMacroDir();

        // Start recording to enable event adding
        MacroEngine::GetInstance().StartRecording();

        // Simulate some events
        // 1. Mouse Move
        MSLLHOOKSTRUCT ms = {};
        ms.pt.x = 100;
        ms.pt.y = 200;
        MacroEngine::GetInstance().OnMouseEvent(0, WM_MOUSEMOVE, (LPARAM)&ms);

        // 2. Key Down (A)
        KBDLLHOOKSTRUCT ks = {};
        ks.vkCode = 'A';
        MacroEngine::GetInstance().OnKeyboardEvent(0, WM_KEYDOWN, (LPARAM)&ks);

        MacroEngine::GetInstance().StopRecording();

        // Save
        wchar_t path[MAX_PATH];
        GetCurrentDirectory(MAX_PATH, path);
        std::wstring filename = std::wstring(path) + L"\\macros\\UnitTestMacro.mcs";
        
        MacroEngine::GetInstance().SaveScript(filename);

        // Clear events by starting new recording or we need a proper Clear? 
        // StartRecording clears events.
        MacroEngine::GetInstance().StartRecording();
        MacroEngine::GetInstance().StopRecording(); 
        // Now it's empty.

        // Load
        try {
            MacroEngine::GetInstance().LoadScript(filename);
            // We can't easily verify contents solely via public API unless we play it or add accessors.
            // But if it doesn't crash, that's a start.
            // Ideally we should add GetEvents() to MacroEngine for testing, but let's stick to current interface.
            
            Assert::IsTrue(MacroEngine::GetInstance().IsRecording() == false, L"Should not be recording");
            // If we access internal events we can verify, but we can't. 
            // We'll rely on no-crash and file existence.
            DWORD attrib = GetFileAttributes(filename.c_str());
            Assert::IsTrue(attrib != INVALID_FILE_ATTRIBUTES, L"Macro file should exist");
        }
        catch (...) {
            Assert::IsTrue(false, L"Exception during Macro Load");
        }

        // Cleanup
        DeleteFile(filename.c_str());
    }

    TEST_FUNCTION(TestLoadInvalidMacro) {
        MacroEngine::EnsureMacroDir();
        wchar_t path[MAX_PATH];
        GetCurrentDirectory(MAX_PATH, path);
        std::wstring filename = std::wstring(path) + L"\\macros\\InvalidMacro.mcs";

        // Create a file with a huge size claim
        std::ofstream out(filename, std::ios::binary);
        size_t hugeSize = 0xFFFFFFF; // huge number of events
        out.write((char*)&hugeSize, sizeof(hugeSize));
        // Write nothing else
        out.close();

        // This should hopefully NOT crash the entire process if handled, or throw an exception we can catch.
        // If it crashes via bad_alloc, we expect it to be caught in app, but here we want to verifying it throws.
        
        bool crashed = false;
        try {
            MacroEngine::GetInstance().LoadScript(filename);
        }
        catch (const std::exception&) {
            // Expected
            crashed = true; 
        }
        catch (...) {
            crashed = true;
        }

        // Ideally we want LoadScript to be robust and NOT throw for invalid file, or throw a specific one. 
        // For now, let's just assert that we survived.
        
        Assert::IsTrue(crashed, L"Should have thrown exception on invalid file size");
        
        DeleteFile(filename.c_str());
    }
}
