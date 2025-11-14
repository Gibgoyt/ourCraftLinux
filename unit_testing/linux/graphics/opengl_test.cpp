#include "../common/test_framework.h"
#include <GL/gl.h>
#include <GL/glx.h>
#include <GLFW/glfw3.h>
#include <fstream>
#include <map>
#include <algorithm>
#include <sstream>

using namespace LinuxTestFramework;

class OpenGLDriverTester {
private:
    GLFWwindow* window = nullptr;
    bool contextCreated = false;

public:
    bool initializeContext() {
        if (!glfwInit()) {
            return false;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

        window = glfwCreateWindow(1, 1, "OpenGL Test", nullptr, nullptr);
        if (!window) {
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(window);
        contextCreated = true;
        return true;
    }

    void cleanup() {
        if (contextCreated) {
            glfwMakeContextCurrent(nullptr);
        }
        if (window) {
            glfwDestroyWindow(window);
        }
        glfwTerminate();
    }

    std::map<std::string, std::string> getGLInfo() {
        std::map<std::string, std::string> info;

        if (contextCreated) {
            const GLubyte* version = glGetString(GL_VERSION);
            const GLubyte* vendor = glGetString(GL_VENDOR);
            const GLubyte* renderer = glGetString(GL_RENDERER);
            const GLubyte* glslVersion = glGetString(GL_SHADING_LANGUAGE_VERSION);

            info["version"] = version ? std::string(reinterpret_cast<const char*>(version)) : "Unknown";
            info["vendor"] = vendor ? std::string(reinterpret_cast<const char*>(vendor)) : "Unknown";
            info["renderer"] = renderer ? std::string(reinterpret_cast<const char*>(renderer)) : "Unknown";
            info["glsl"] = glslVersion ? std::string(reinterpret_cast<const char*>(glslVersion)) : "Unknown";
        }

        return info;
    }

    bool checkRequiredExtensions() {
        if (!contextCreated) return false;

        std::vector<std::string> requiredExtensions = {
            "GL_ARB_shader_storage_buffer_object",
            "GL_ARB_uniform_buffer_object",
            "GL_ARB_vertex_buffer_object",
            "GL_ARB_framebuffer_object",
            "GL_ARB_texture_storage",
            "GL_ARB_vertex_array_object"
        };

        // Use the older method that works with all OpenGL versions
        std::vector<std::string> availableExtensions;
        const GLubyte* extensionString = glGetString(GL_EXTENSIONS);
        if (extensionString) {
            std::string extStr(reinterpret_cast<const char*>(extensionString));
            std::stringstream ss(extStr);
            std::string extension;

            while (ss >> extension) {
                availableExtensions.push_back(extension);
            }
        }

        bool allSupported = true;
        for (const auto& required : requiredExtensions) {
            bool found = std::find(availableExtensions.begin(), availableExtensions.end(), required)
                        != availableExtensions.end();

            if (found) {
                std::cout << "✅ " << required << std::endl;
            } else {
                std::cout << "❌ " << required << " - MISSING" << std::endl;
                allSupported = false;
            }
        }

        return allSupported;
    }

    std::map<std::string, GLint> getGLLimits() {
        std::map<std::string, GLint> limits;

        if (contextCreated) {
            GLint value;

            glGetIntegerv(GL_MAX_TEXTURE_SIZE, &value);
            limits["max_texture_size"] = value;

            glGetIntegerv(GL_MAX_TEXTURE_UNITS, &value);
            limits["max_texture_units"] = value;

            glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &value);
            limits["max_combined_texture_units"] = value;

            glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &value);
            limits["max_vertex_attribs"] = value;

            glGetIntegerv(GL_MAX_UNIFORM_BUFFER_BINDINGS, &value);
            limits["max_uniform_buffer_bindings"] = value;

            glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &value);
            limits["max_ssbo_bindings"] = value;
        }

        return limits;
    }

    ~OpenGLDriverTester() {
        cleanup();
    }
};

int main() {
    TestSuite suite("OpenGL Driver Validation", true);

    OpenGLDriverTester glTester;

    // Test 1: OpenGL driver availability
    REGISTER_TEST(suite, "OpenGL Driver Detection", "driver",
                 "Check if OpenGL drivers are properly installed") {
        std::string glxInfo = Utils::executeCommand("which glxinfo");
        if (!glxInfo.empty()) {
            std::cout << "✅ glxinfo utility found" << std::endl;

            std::string driverInfo = Utils::executeCommand("glxinfo | grep 'direct rendering'");
            std::cout << "Driver info: " << driverInfo << std::endl;

            if (driverInfo.find("Yes") != std::string::npos) {
                std::cout << "✅ Direct rendering enabled" << std::endl;
                TEST_PASS();
            } else {
                std::cout << "⚠️  Direct rendering may not be available" << std::endl;
                return TestResult::WARNING;
            }
        } else {
            std::cout << "⚠️  glxinfo not found - install mesa-utils package" << std::endl;
            return TestResult::WARNING;
        }
    }, "Verify OpenGL driver installation");

    // Test 2: DRI devices
    REGISTER_TEST(suite, "DRI Device Detection", "driver",
                 "Check for Direct Rendering Infrastructure devices") {
        if (Utils::directoryExists("/dev/dri")) {
            auto driDevices = Utils::listDirectory("/dev/dri");
            std::cout << "DRI devices found:" << std::endl;

            bool hasRenderNodes = false;
            bool hasCardNodes = false;

            for (const auto& device : driDevices) {
                std::cout << "  - /dev/dri/" << device << std::endl;
                if (device.find("renderD") == 0) hasRenderNodes = true;
                if (device.find("card") == 0) hasCardNodes = true;
            }

            if (hasCardNodes) {
                std::cout << "✅ Graphics card nodes found" << std::endl;
                TEST_PASS();
            } else {
                std::cout << "❌ No graphics card nodes found" << std::endl;
                return TestResult::FAIL;
            }
        } else {
            std::cout << "❌ /dev/dri directory not found - GPU drivers not loaded" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check DRI device availability");

    // Test 3: OpenGL context creation
    REGISTER_TEST(suite, "OpenGL Context Creation", "context",
                 "Test OpenGL context initialization") {
        if (glTester.initializeContext()) {
            std::cout << "✅ OpenGL context created successfully" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Failed to create OpenGL context" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test basic OpenGL context creation");

    // Test 4: OpenGL information
    REGISTER_TEST(suite, "OpenGL Information", "info",
                 "Gather OpenGL version and vendor information") {
        auto glInfo = glTester.getGLInfo();

        std::cout << "OpenGL Information:" << std::endl;
        std::cout << "  Version: " << glInfo["version"] << std::endl;
        std::cout << "  Vendor: " << glInfo["vendor"] << std::endl;
        std::cout << "  Renderer: " << glInfo["renderer"] << std::endl;
        std::cout << "  GLSL Version: " << glInfo["glsl"] << std::endl;

        // Check if version is sufficient
        std::string version = glInfo["version"];
        if (version.find("4.") == 0) {
            std::cout << "✅ OpenGL 4.x detected" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  OpenGL version may be insufficient" << std::endl;
            return TestResult::WARNING;
        }
    }, "Display OpenGL version and capabilities");

    // Test 5: Required extensions check
    REGISTER_TEST(suite, "Required Extensions", "extensions",
                 "Verify essential OpenGL extensions are available") {
        std::cout << "Checking required OpenGL extensions:" << std::endl;

        if (glTester.checkRequiredExtensions()) {
            std::cout << "✅ All required extensions are supported" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Some required extensions are missing" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check for essential OpenGL extensions");

    // Test 6: OpenGL limits and capabilities
    REGISTER_TEST(suite, "OpenGL Limits", "limits",
                 "Check OpenGL implementation limits") {
        auto limits = glTester.getGLLimits();

        std::cout << "OpenGL Implementation Limits:" << std::endl;

        for (const auto& limit : limits) {
            std::cout << "  " << limit.first << ": " << limit.second << std::endl;
        }

        // Check minimum requirements
        bool adequate = true;

        if (limits["max_texture_size"] < 2048) {
            std::cout << "⚠️  Max texture size is quite small: " << limits["max_texture_size"] << std::endl;
            adequate = false;
        }

        if (limits["max_combined_texture_units"] < 32) {
            std::cout << "⚠️  Limited texture units: " << limits["max_combined_texture_units"] << std::endl;
            adequate = false;
        }

        if (adequate) {
            std::cout << "✅ OpenGL limits are adequate for OurCraft" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  OpenGL limits may cause performance issues" << std::endl;
            return TestResult::WARNING;
        }
    }, "Verify OpenGL implementation limits");

    // Test 7: Mesa driver version
    REGISTER_TEST(suite, "Mesa Driver Version", "mesa",
                 "Check Mesa driver version if applicable") {
        std::string mesaInfo = Utils::executeCommand("glxinfo 2>/dev/null | grep 'OpenGL version' | head -1");

        if (!mesaInfo.empty()) {
            std::cout << "Mesa/Driver info: " << mesaInfo << std::endl;

            if (mesaInfo.find("Mesa") != std::string::npos) {
                std::cout << "✅ Mesa drivers detected" << std::endl;

                // Extract Mesa version if possible
                std::size_t mesaPos = mesaInfo.find("Mesa");
                if (mesaPos != std::string::npos) {
                    std::string versionPart = mesaInfo.substr(mesaPos);
                    std::cout << "Mesa driver: " << versionPart << std::endl;
                }
                TEST_PASS();
            } else {
                std::cout << "✅ Non-Mesa drivers detected (likely proprietary)" << std::endl;
                TEST_PASS();
            }
        } else {
            std::cout << "⚠️  Unable to determine driver version" << std::endl;
            return TestResult::WARNING;
        }
    }, "Check Mesa or proprietary driver version");

    // Run all tests
    suite.runAllTests();

    return 0;
}