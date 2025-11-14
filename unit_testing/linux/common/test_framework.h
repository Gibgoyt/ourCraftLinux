#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <chrono>
#include <sstream>

namespace LinuxTestFramework {

    // Color codes for terminal output
    namespace Colors {
        const std::string RESET = "\033[0m";
        const std::string RED = "\033[31m";
        const std::string GREEN = "\033[32m";
        const std::string YELLOW = "\033[33m";
        const std::string BLUE = "\033[34m";
        const std::string MAGENTA = "\033[35m";
        const std::string CYAN = "\033[36m";
        const std::string WHITE = "\033[37m";
        const std::string BOLD = "\033[1m";
    }

    // Test result enumeration
    enum class TestResult {
        PASS,
        FAIL,
        WARNING,
        SKIP
    };

    // Individual test case structure
    struct TestCase {
        std::string name;
        std::string category;
        std::function<TestResult()> testFunction;
        std::string description;
    };

    // Test execution result
    struct TestExecutionResult {
        TestResult result;
        std::string message;
        double executionTimeMs;
        std::vector<std::string> details;
    };

    // Main test suite class
    class TestSuite {
    private:
        std::vector<TestCase> testCases;
        std::string suiteName;
        bool verboseOutput;

    public:
        TestSuite(const std::string& name, bool verbose = false);

        // Test registration
        void addTest(const std::string& name, const std::string& category,
                    std::function<TestResult()> testFunc, const std::string& description = "");

        // Test execution
        TestExecutionResult runTest(const TestCase& test);
        void runAllTests();
        void runCategory(const std::string& category);

        // Results and reporting
        void printHeader();
        void printTestResult(const std::string& testName, const TestExecutionResult& result);
        void printSummary();

        // Utility methods
        void setVerbose(bool verbose) { verboseOutput = verbose; }
        size_t getTestCount() const { return testCases.size(); }

    private:
        int passCount = 0;
        int failCount = 0;
        int warningCount = 0;
        int skipCount = 0;
        std::vector<std::string> failedTests;
        std::vector<std::string> warningTests;
    };

    // Assertion macros and helpers
    class TestAssertions {
    public:
        static TestResult assertTrue(bool condition, const std::string& message = "");
        static TestResult assertFalse(bool condition, const std::string& message = "");
        static TestResult assertEqual(const std::string& expected, const std::string& actual, const std::string& message = "");
        static TestResult assertNotNull(const void* ptr, const std::string& message = "");
        static TestResult assertFileExists(const std::string& filepath, const std::string& message = "");
        static TestResult assertDirectoryExists(const std::string& dirpath, const std::string& message = "");

        // OpenGL specific assertions
        static TestResult assertOpenGLVersion(int major, int minor, const std::string& message = "");
        static TestResult assertOpenGLExtension(const std::string& extension, const std::string& message = "");

        // System specific assertions
        static TestResult assertCommandExists(const std::string& command, const std::string& message = "");
        static TestResult assertLibraryExists(const std::string& library, const std::string& message = "");
    };

    // Utility functions
    namespace Utils {
        std::string getCurrentTimestamp();
        std::string formatBytes(size_t bytes);
        std::vector<std::string> listDirectory(const std::string& path);
        bool fileExists(const std::string& filepath);
        bool directoryExists(const std::string& dirpath);
        std::string executeCommand(const std::string& command);
        bool checkLibraryAvailable(const std::string& library);

        // String utility for C++17 compatibility
        bool endsWith(const std::string& str, const std::string& suffix);

        // System information gathering
        std::string getOSInfo();
        std::string getCPUInfo();
        std::string getGPUInfo();
        std::string getMemoryInfo();
        std::string getAudioInfo();
    }

    // Specialized test helpers for OurCraft
    namespace OurCraftHelpers {
        // Resource path validation
        TestResult validateResourcePath();
        std::vector<std::string> findMissingShaders();
        std::vector<std::string> findMissingTextures();
        std::vector<std::string> findMissing3DModels();

        // OpenGL capability testing
        TestResult checkBindlessTextureSupport();
        TestResult checkOpenGLVersion();
        std::vector<std::string> getSupportedOpenGLExtensions();

        // Audio system validation
        TestResult checkALSADevices();
        TestResult checkRaudioBackend();

        // Dependency validation
        TestResult checkAssimp();
        TestResult checkGLFW();
        TestResult checkENet();
        TestResult checkFastNoise();
    }
}

// Convenient macros for test definitions
#define REGISTER_TEST(suite, name, category, description) \
    suite.addTest(name, category, [&]() -> LinuxTestFramework::TestResult

#define TEST_PASS() return LinuxTestFramework::TestResult::PASS
#define TEST_FAIL(msg) { std::cout << "FAIL: " << msg << std::endl; return LinuxTestFramework::TestResult::FAIL; }
#define TEST_WARNING(msg) { std::cout << "WARNING: " << msg << std::endl; return LinuxTestFramework::TestResult::WARNING; }
#define TEST_SKIP(msg) { std::cout << "SKIP: " << msg << std::endl; return LinuxTestFramework::TestResult::SKIP; }

// Assertion macros for easy usage
#define ASSERT_TRUE(condition) \
    if (LinuxTestFramework::TestAssertions::assertTrue(condition, #condition) != LinuxTestFramework::TestResult::PASS) \
        return LinuxTestFramework::TestResult::FAIL

#define ASSERT_FILE_EXISTS(filepath) \
    if (LinuxTestFramework::TestAssertions::assertFileExists(filepath, "File: " + std::string(filepath)) != LinuxTestFramework::TestResult::PASS) \
        return LinuxTestFramework::TestResult::FAIL

#define ASSERT_DIR_EXISTS(dirpath) \
    if (LinuxTestFramework::TestAssertions::assertDirectoryExists(dirpath, "Directory: " + std::string(dirpath)) != LinuxTestFramework::TestResult::PASS) \
        return LinuxTestFramework::TestResult::FAIL

// Function declarations
namespace LinuxTestFramework {
    void displaySystemInformation();
}