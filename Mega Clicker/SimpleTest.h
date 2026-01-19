#pragma once
#include <vector>
#include <string>
#include <functional>
#include <cmath>
#include <windows.h>
#include <sstream>

namespace SimpleTest {

    // Exception type for assertion failures
    struct TestFailure {
        std::wstring message;
    };

    // Assertion helper class
    class Assert {
    public:
        static void IsTrue(bool condition, const wchar_t* message = L"Assertion Failed: Expected True") {
            if (!condition) throw TestFailure{ message };
        }

        static void IsFalse(bool condition, const wchar_t* message = L"Assertion Failed: Expected False") {
            if (condition) throw TestFailure{ message };
        }

        template<typename T>
        static void AreEqual(const T& expected, const T& actual, const wchar_t* message = L"Assertion Failed: Values not equal") {
            if (expected != actual) throw TestFailure{ message };
        }

        static void AreEqual(double expected, double actual, double tolerance, const wchar_t* message = L"Assertion Failed: Doubles not equal") {
            if (std::abs(expected - actual) > tolerance) throw TestFailure{ message };
        }

        static void AreEqual(const wchar_t* expected, const wchar_t* actual, const wchar_t* message = L"Assertion Failed: Strings not equal") {
            if (std::wstring(expected) != std::wstring(actual)) throw TestFailure{ message };
        }
    };

    // Test Registration
    using TestFunc = std::function<void()>;

    struct TestInfo {
        std::wstring name;
        TestFunc func;
    };

    // Singleton registry
    inline std::vector<TestInfo>& GetRegistry() {
        static std::vector<TestInfo> registry;
        return registry;
    }

    struct AutoRegistrar {
        AutoRegistrar(const std::wstring& name, TestFunc func) {
            GetRegistry().push_back({ name, func });
        }
    };

    inline void RunAll() {
        int passed = 0;
        int failed = 0;
        std::wstringstream output;

        output << L"Running Unit Tests...\n";
        OutputDebugStringW(output.str().c_str());

        for (const auto& test : GetRegistry()) {
            std::wstringstream testLog;
            try {
                test.func();
                passed++;
                testLog << L"[PASS] " << test.name << L"\n";
            }
            catch (const TestFailure& f) {
                failed++;
                testLog << L"[FAIL] " << test.name << L" - " << f.message << L"\n";
            }
            catch (...) {
                failed++;
                testLog << L"[FAIL] " << test.name << L" - Unknown Exception\n";
            }
            OutputDebugStringW(testLog.str().c_str());
        }

        std::wstringstream summary;
        summary << L"Test Results: " << passed << L" Passed, " << failed << L" Failed.\n";
        OutputDebugStringW(summary.str().c_str());

        // Optional: Show message box if specific tests failed or just to notify
        if (failed > 0) {
            MessageBoxW(NULL, summary.str().c_str(), L"Unit Tests Failed", MB_OK | MB_ICONERROR);
        } else {
             // MessageBoxW(NULL, summary.str().c_str(), L"Unit Tests Passed", MB_OK | MB_ICONINFORMATION);
        }
    }
}
