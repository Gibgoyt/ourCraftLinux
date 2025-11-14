#include "test_framework.h"
#include <iostream>
#include <iomanip>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cstdlib>
#include <unistd.h>
#include <sys/utsname.h>
#include <dlfcn.h>
#include <GL/gl.h>

namespace LinuxTestFramework {

    // TestSuite Implementation
    TestSuite::TestSuite(const std::string& name, bool verbose)
        : suiteName(name), verboseOutput(verbose) {}

    void TestSuite::addTest(const std::string& name, const std::string& category,
                           std::function<TestResult()> testFunc, const std::string& description) {
        testCases.push_back({name, category, testFunc, description});
    }

    TestExecutionResult TestSuite::runTest(const TestCase& test) {
        TestExecutionResult result;

        auto startTime = std::chrono::high_resolution_clock::now();

        try {
            result.result = test.testFunction();
        } catch (const std::exception& e) {
            result.result = TestResult::FAIL;
            result.message = "Exception: " + std::string(e.what());
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
        result.executionTimeMs = duration.count() / 1000.0;

        return result;
    }

    void TestSuite::runAllTests() {
        printHeader();

        for (const auto& test : testCases) {
            TestExecutionResult result = runTest(test);
            printTestResult(test.name, result);

            switch (result.result) {
                case TestResult::PASS: passCount++; break;
                case TestResult::FAIL: failCount++; failedTests.push_back(test.name); break;
                case TestResult::WARNING: warningCount++; warningTests.push_back(test.name); break;
                case TestResult::SKIP: skipCount++; break;
            }
        }

        printSummary();
    }

    void TestSuite::runCategory(const std::string& category) {
        printHeader();
        std::cout << Colors::CYAN << "Running category: " << category << Colors::RESET << std::endl << std::endl;

        for (const auto& test : testCases) {
            if (test.category == category) {
                TestExecutionResult result = runTest(test);
                printTestResult(test.name, result);

                switch (result.result) {
                    case TestResult::PASS: passCount++; break;
                    case TestResult::FAIL: failCount++; failedTests.push_back(test.name); break;
                    case TestResult::WARNING: warningCount++; warningTests.push_back(test.name); break;
                    case TestResult::SKIP: skipCount++; break;
                }
            }
        }

        printSummary();
    }

    void TestSuite::printHeader() {
        std::cout << Colors::BOLD << Colors::BLUE <<
            "┌──────────────────────────────────────────────────────────────────────┐" << std::endl;
        std::cout << "│                    OURCRAFT LINUX TEST SUITE                        │" << std::endl;
        std::cout << "│                  Driver & Dependency Verification                   │" << std::endl;
        std::cout << "└──────────────────────────────────────────────────────────────────────┘" <<
            Colors::RESET << std::endl << std::endl;

        std::cout << Colors::YELLOW << "Suite: " << suiteName << Colors::RESET << std::endl;
        std::cout << Colors::YELLOW << "Time: " << Utils::getCurrentTimestamp() << Colors::RESET << std::endl;
        std::cout << Colors::YELLOW << "Tests: " << testCases.size() << Colors::RESET << std::endl << std::endl;
    }

    void TestSuite::printTestResult(const std::string& testName, const TestExecutionResult& result) {
        std::string statusSymbol;
        std::string statusColor;
        std::string statusText;

        switch (result.result) {
            case TestResult::PASS:
                statusSymbol = "✅";
                statusColor = Colors::GREEN;
                statusText = "PASS";
                break;
            case TestResult::FAIL:
                statusSymbol = "❌";
                statusColor = Colors::RED;
                statusText = "FAIL";
                break;
            case TestResult::WARNING:
                statusSymbol = "⚠️ ";
                statusColor = Colors::YELLOW;
                statusText = "WARN";
                break;
            case TestResult::SKIP:
                statusSymbol = "⏭️ ";
                statusColor = Colors::CYAN;
                statusText = "SKIP";
                break;
        }

        std::cout << statusSymbol << " " << statusColor << statusText << Colors::RESET
                  << " " << testName
                  << Colors::MAGENTA << " (" << std::fixed << std::setprecision(2)
                  << result.executionTimeMs << "ms)" << Colors::RESET;

        if (!result.message.empty()) {
            std::cout << " - " << result.message;
        }

        std::cout << std::endl;

        if (verboseOutput && !result.details.empty()) {
            for (const auto& detail : result.details) {
                std::cout << "    " << Colors::WHITE << detail << Colors::RESET << std::endl;
            }
        }
    }

    void TestSuite::printSummary() {
        std::cout << std::endl << Colors::BOLD << "TEST SUMMARY:" << Colors::RESET << std::endl;
        std::cout << "─────────────" << std::endl;

        int totalTests = passCount + failCount + warningCount + skipCount;

        if (passCount > 0) {
            std::cout << Colors::GREEN << "✅ Passed: " << passCount << Colors::RESET << std::endl;
        }
        if (failCount > 0) {
            std::cout << Colors::RED << "❌ Failed: " << failCount << Colors::RESET << std::endl;
        }
        if (warningCount > 0) {
            std::cout << Colors::YELLOW << "⚠️  Warnings: " << warningCount << Colors::RESET << std::endl;
        }
        if (skipCount > 0) {
            std::cout << Colors::CYAN << "⏭️  Skipped: " << skipCount << Colors::RESET << std::endl;
        }

        std::cout << Colors::BOLD << "Total: " << totalTests << Colors::RESET << std::endl << std::endl;

        if (!failedTests.empty()) {
            std::cout << Colors::RED << "FAILED TESTS:" << Colors::RESET << std::endl;
            for (const auto& test : failedTests) {
                std::cout << "  • " << test << std::endl;
            }
            std::cout << std::endl;
        }

        if (!warningTests.empty()) {
            std::cout << Colors::YELLOW << "TESTS WITH WARNINGS:" << Colors::RESET << std::endl;
            for (const auto& test : warningTests) {
                std::cout << "  • " << test << std::endl;
            }
            std::cout << std::endl;
        }

        // Overall status
        if (failCount == 0) {
            if (warningCount == 0) {
                std::cout << Colors::GREEN << Colors::BOLD << "🎉 ALL TESTS PASSED!" << Colors::RESET << std::endl;
            } else {
                std::cout << Colors::YELLOW << Colors::BOLD << "⚠️  TESTS COMPLETED WITH WARNINGS" << Colors::RESET << std::endl;
            }
        } else {
            std::cout << Colors::RED << Colors::BOLD << "❌ SOME TESTS FAILED - SYSTEM MAY NOT BE READY" << Colors::RESET << std::endl;
        }
    }

    // TestAssertions Implementation
    TestResult TestAssertions::assertTrue(bool condition, const std::string& message) {
        if (!condition) {
            std::cout << "Assertion failed: " << (message.empty() ? "Expected true" : message) << std::endl;
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    TestResult TestAssertions::assertFalse(bool condition, const std::string& message) {
        if (condition) {
            std::cout << "Assertion failed: " << (message.empty() ? "Expected false" : message) << std::endl;
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    TestResult TestAssertions::assertEqual(const std::string& expected, const std::string& actual, const std::string& message) {
        if (expected != actual) {
            std::cout << "Assertion failed: " << (message.empty() ? "Values not equal" : message) << std::endl;
            std::cout << "  Expected: '" << expected << "'" << std::endl;
            std::cout << "  Actual:   '" << actual << "'" << std::endl;
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    TestResult TestAssertions::assertNotNull(const void* ptr, const std::string& message) {
        if (ptr == nullptr) {
            std::cout << "Assertion failed: " << (message.empty() ? "Pointer is null" : message) << std::endl;
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    TestResult TestAssertions::assertFileExists(const std::string& filepath, const std::string& message) {
        if (!Utils::fileExists(filepath)) {
            std::cout << "File not found: " << filepath << std::endl;
            if (!message.empty()) {
                std::cout << "Message: " << message << std::endl;
            }
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    TestResult TestAssertions::assertDirectoryExists(const std::string& dirpath, const std::string& message) {
        if (!Utils::directoryExists(dirpath)) {
            std::cout << "Directory not found: " << dirpath << std::endl;
            if (!message.empty()) {
                std::cout << "Message: " << message << std::endl;
            }
            return TestResult::FAIL;
        }
        return TestResult::PASS;
    }

    // Utils Implementation
    namespace Utils {
        std::string getCurrentTimestamp() {
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            std::stringstream ss;
            ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
            return ss.str();
        }

        std::string formatBytes(size_t bytes) {
            const char* suffixes[] = {"B", "KB", "MB", "GB", "TB"};
            int suffixIndex = 0;
            double size = static_cast<double>(bytes);

            while (size >= 1024 && suffixIndex < 4) {
                size /= 1024;
                suffixIndex++;
            }

            std::stringstream ss;
            ss << std::fixed << std::setprecision(2) << size << " " << suffixes[suffixIndex];
            return ss.str();
        }

        std::vector<std::string> listDirectory(const std::string& path) {
            std::vector<std::string> files;
            try {
                for (const auto& entry : std::filesystem::directory_iterator(path)) {
                    files.push_back(entry.path().filename().string());
                }
            } catch (const std::exception&) {
                // Directory doesn't exist or can't be read
            }
            return files;
        }

        bool fileExists(const std::string& filepath) {
            return std::filesystem::exists(filepath) && std::filesystem::is_regular_file(filepath);
        }

        bool directoryExists(const std::string& dirpath) {
            return std::filesystem::exists(dirpath) && std::filesystem::is_directory(dirpath);
        }

        std::string executeCommand(const std::string& command) {
            FILE* pipe = popen(command.c_str(), "r");
            if (!pipe) {
                return "";
            }

            std::string result;
            char buffer[128];
            while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
                result += buffer;
            }

            pclose(pipe);
            return result;
        }

        bool checkLibraryAvailable(const std::string& library) {
            void* handle = dlopen(library.c_str(), RTLD_LAZY);
            if (handle) {
                dlclose(handle);
                return true;
            }
            return false;
        }

        bool endsWith(const std::string& str, const std::string& suffix) {
            if (str.length() >= suffix.length()) {
                return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
            }
            return false;
        }

        std::string getOSInfo() {
            struct utsname unameData;
            if (uname(&unameData) == 0) {
                std::stringstream ss;
                ss << unameData.sysname << " " << unameData.release << " " << unameData.machine;
                return ss.str();
            }
            return "Unknown";
        }

        std::string getCPUInfo() {
            std::ifstream cpuinfo("/proc/cpuinfo");
            std::string line;
            while (std::getline(cpuinfo, line)) {
                if (line.find("model name") != std::string::npos) {
                    size_t pos = line.find(": ");
                    if (pos != std::string::npos) {
                        return line.substr(pos + 2);
                    }
                }
            }
            return "Unknown";
        }

        std::string getGPUInfo() {
            std::string result = executeCommand("lspci | grep -i vga");
            if (result.empty()) {
                result = executeCommand("lspci | grep -i display");
            }
            return result.empty() ? "Unknown" : result;
        }

        std::string getMemoryInfo() {
            std::ifstream meminfo("/proc/meminfo");
            std::string line;
            size_t totalMemKB = 0;

            while (std::getline(meminfo, line)) {
                if (line.find("MemTotal:") != std::string::npos) {
                    std::stringstream ss(line);
                    std::string key, value, unit;
                    ss >> key >> value >> unit;
                    totalMemKB = std::stoull(value);
                    break;
                }
            }

            return formatBytes(totalMemKB * 1024);
        }

        std::string getAudioInfo() {
            std::string result = executeCommand("aplay -l 2>/dev/null | head -10");
            return result.empty() ? "No audio devices found" : result;
        }
    }
}