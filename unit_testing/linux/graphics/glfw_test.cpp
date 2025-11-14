#include "../common/test_framework.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <iomanip>

using namespace LinuxTestFramework;

class GLFWTester {
private:
    bool initialized = false;
    GLFWwindow* testWindow = nullptr;

public:
    bool initializeGLFW() {
        if (glfwInit()) {
            initialized = true;
            std::cout << "✅ GLFW initialized successfully" << std::endl;

            // Get version info
            int major, minor, rev;
            glfwGetVersion(&major, &minor, &rev);
            std::cout << "GLFW Version: " << major << "." << minor << "." << rev << std::endl;

            return true;
        }
        return false;
    }

    std::string getVersionString() {
        return std::string(glfwGetVersionString());
    }

    bool testWindowCreation() {
        if (!initialized) return false;

        // Set window hints for compatibility
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // Hidden window for testing

        testWindow = glfwCreateWindow(800, 600, "OurCraft Test Window", nullptr, nullptr);

        if (testWindow) {
            std::cout << "✅ Test window created successfully" << std::endl;
            return true;
        } else {
            std::cout << "❌ Failed to create test window" << std::endl;
            return false;
        }
    }

    bool testContextSwitching() {
        if (!testWindow) return false;

        glfwMakeContextCurrent(testWindow);
        std::cout << "✅ OpenGL context made current" << std::endl;

        // Test context queries
        const GLubyte* version = glGetString(GL_VERSION);
        if (version) {
            std::cout << "OpenGL Version: " << std::string(reinterpret_cast<const char*>(version)) << std::endl;
            return true;
        }

        return false;
    }

    bool testInputCallbacks() {
        if (!testWindow) return false;

        // Set up callbacks to test input system
        glfwSetKeyCallback(testWindow, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
            // Callback test - just verify it can be set
        });

        glfwSetMouseButtonCallback(testWindow, [](GLFWwindow* window, int button, int action, int mods) {
            // Mouse callback test
        });

        glfwSetCursorPosCallback(testWindow, [](GLFWwindow* window, double xpos, double ypos) {
            // Cursor position callback test
        });

        std::cout << "✅ Input callbacks set successfully" << std::endl;
        return true;
    }

    std::vector<std::string> getAvailableMonitors() {
        std::vector<std::string> monitors;

        if (!initialized) return monitors;

        int monitorCount;
        GLFWmonitor** glfwMonitors = glfwGetMonitors(&monitorCount);

        for (int i = 0; i < monitorCount; i++) {
            const char* name = glfwGetMonitorName(glfwMonitors[i]);
            if (name) {
                monitors.push_back(std::string(name));

                // Get monitor physical size
                int widthMM, heightMM;
                glfwGetMonitorPhysicalSize(glfwMonitors[i], &widthMM, &heightMM);

                // Get monitor video mode
                const GLFWvidmode* mode = glfwGetVideoMode(glfwMonitors[i]);
                if (mode) {
                    std::cout << "Monitor " << i << ": " << name
                              << " (" << mode->width << "x" << mode->height << "@" << mode->refreshRate << "Hz)"
                              << " [" << widthMM << "x" << heightMM << "mm]" << std::endl;
                }
            }
        }

        return monitors;
    }

    bool testSwapBuffers() {
        if (!testWindow) return false;

        // Test buffer swapping
        glfwSwapBuffers(testWindow);
        std::cout << "✅ Buffer swap completed" << std::endl;
        return true;
    }

    void cleanup() {
        if (testWindow) {
            glfwDestroyWindow(testWindow);
            testWindow = nullptr;
        }

        if (initialized) {
            glfwTerminate();
            initialized = false;
        }
    }

    ~GLFWTester() {
        cleanup();
    }
};

// Error callback for GLFW
void glfwErrorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

int main() {
    TestSuite suite("GLFW Window and Input System", true);

    // Set error callback
    glfwSetErrorCallback(glfwErrorCallback);

    GLFWTester glfwTester;

    // Test 1: GLFW library availability
    REGISTER_TEST(suite, "GLFW Library Availability", "library",
                 "Check if GLFW library is properly installed") {
        // Check if GLFW shared library exists
        bool libFound = Utils::checkLibraryAvailable("libglfw.so");

        if (libFound) {
            std::cout << "✅ GLFW shared library found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ GLFW shared library not found" << std::endl;
            std::cout << "Install with: sudo apt install libglfw3-dev" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check GLFW library installation");

    // Test 2: GLFW initialization
    REGISTER_TEST(suite, "GLFW Initialization", "init",
                 "Test GLFW library initialization") {
        if (glfwTester.initializeGLFW()) {
            std::cout << "Version string: " << glfwTester.getVersionString() << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ GLFW initialization failed" << std::endl;
            return TestResult::FAIL;
        }
    }, "Initialize GLFW library");

    // Test 3: Display server connection
    REGISTER_TEST(suite, "Display Server Connection", "display",
                 "Verify connection to X11 or Wayland display server") {
        // Check if we're in X11 or Wayland environment
        const char* waylandDisplay = getenv("WAYLAND_DISPLAY");
        const char* x11Display = getenv("DISPLAY");

        if (waylandDisplay) {
            std::cout << "✅ Wayland display detected: " << waylandDisplay << std::endl;
            TEST_PASS();
        } else if (x11Display) {
            std::cout << "✅ X11 display detected: " << x11Display << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ No display server environment detected" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check display server environment");

    // Test 4: Monitor detection
    REGISTER_TEST(suite, "Monitor Detection", "monitors",
                 "Detect and enumerate available monitors") {
        auto monitors = glfwTester.getAvailableMonitors();

        if (!monitors.empty()) {
            std::cout << "✅ Found " << monitors.size() << " monitor(s)" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  No monitors detected" << std::endl;
            return TestResult::WARNING;
        }
    }, "Enumerate available displays");

    // Test 5: Window creation
    REGISTER_TEST(suite, "Window Creation", "window",
                 "Test GLFW window creation") {
        if (glfwTester.testWindowCreation()) {
            TEST_PASS();
        } else {
            std::cout << "❌ Window creation failed - check OpenGL drivers" << std::endl;
            return TestResult::FAIL;
        }
    }, "Create test window");

    // Test 6: OpenGL context
    REGISTER_TEST(suite, "OpenGL Context", "context",
                 "Test OpenGL context creation and activation") {
        if (glfwTester.testContextSwitching()) {
            TEST_PASS();
        } else {
            std::cout << "❌ OpenGL context creation failed" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test OpenGL context handling");

    // Test 7: Input system
    REGISTER_TEST(suite, "Input System", "input",
                 "Test keyboard and mouse input callback system") {
        if (glfwTester.testInputCallbacks()) {
            TEST_PASS();
        } else {
            std::cout << "❌ Input callback system failed" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test input handling callbacks");

    // Test 8: Buffer swapping
    REGISTER_TEST(suite, "Buffer Swapping", "rendering",
                 "Test double buffer swapping for smooth rendering") {
        if (glfwTester.testSwapBuffers()) {
            TEST_PASS();
        } else {
            std::cout << "❌ Buffer swapping failed" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test buffer swap functionality");

    // Test 9: Performance test
    REGISTER_TEST(suite, "Performance Test", "performance",
                 "Measure GLFW operation performance") {
        auto startTime = std::chrono::high_resolution_clock::now();

        // Simulate rapid window operations
        for (int i = 0; i < 100; i++) {
            glfwPollEvents();
            if (i % 10 == 0) {
                glfwTester.testSwapBuffers();
            }
        }

        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);

        double msPerOperation = duration.count() / 100.0 / 1000.0;
        std::cout << "Average operation time: " << std::fixed << std::setprecision(3)
                  << msPerOperation << "ms" << std::endl;

        if (msPerOperation < 1.0) {
            std::cout << "✅ Good GLFW performance" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  GLFW operations seem slow" << std::endl;
            return TestResult::WARNING;
        }
    }, "Measure GLFW operation performance");

    // Run all tests
    suite.runAllTests();

    return 0;
}