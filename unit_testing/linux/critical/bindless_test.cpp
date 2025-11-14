#include "../common/test_framework.h"
#include <GL/gl.h>
#include <GL/glx.h>
#include <GLFW/glfw3.h>
#include <dlfcn.h>
#include <algorithm>
#include <sstream>

using namespace LinuxTestFramework;

// OpenGL function pointer types
typedef const GLubyte* (*PFNGLGETSTRINGPROC)(GLenum name);
typedef const GLubyte* (*PFNGLGETSTRINGIPROC)(GLenum name, GLuint index);
typedef void (*PFNGLGETINTEGERVIPROC)(GLenum pname, GLint *data);

class OpenGLTester {
private:
    GLFWwindow* window = nullptr;
    bool contextCreated = false;

public:
    bool initializeOpenGL() {
        if (!glfwInit()) {
            std::cout << "❌ Failed to initialize GLFW" << std::endl;
            return false;
        }

        // Set OpenGL version hints
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE); // Hidden window
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        window = glfwCreateWindow(1, 1, "OurCraft Test", nullptr, nullptr);
        if (!window) {
            std::cout << "❌ Failed to create OpenGL context" << std::endl;
            glfwTerminate();
            return false;
        }

        glfwMakeContextCurrent(window);
        contextCreated = true;

        std::cout << "✅ OpenGL context created successfully" << std::endl;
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
        contextCreated = false;
        window = nullptr;
    }

    std::string getOpenGLVersion() {
        if (!contextCreated) return "No context";

        const GLubyte* version = glGetString(GL_VERSION);
        if (version) {
            return std::string(reinterpret_cast<const char*>(version));
        }
        return "Unknown";
    }

    std::string getOpenGLRenderer() {
        if (!contextCreated) return "No context";

        const GLubyte* renderer = glGetString(GL_RENDERER);
        if (renderer) {
            return std::string(reinterpret_cast<const char*>(renderer));
        }
        return "Unknown";
    }

    std::string getOpenGLVendor() {
        if (!contextCreated) return "No context";

        const GLubyte* vendor = glGetString(GL_VENDOR);
        if (vendor) {
            return std::string(reinterpret_cast<const char*>(vendor));
        }
        return "Unknown";
    }

    std::vector<std::string> getOpenGLExtensions() {
        std::vector<std::string> extensions;

        if (!contextCreated) return extensions;

        // Use the older method that works with all OpenGL versions
        const GLubyte* extensionString = glGetString(GL_EXTENSIONS);
        if (extensionString) {
            std::string extStr(reinterpret_cast<const char*>(extensionString));
            std::stringstream ss(extStr);
            std::string extension;

            while (ss >> extension) {
                extensions.push_back(extension);
            }
        }

        return extensions;
    }

    bool checkExtensionSupport(const std::string& extensionName) {
        auto extensions = getOpenGLExtensions();
        return std::find(extensions.begin(), extensions.end(), extensionName) != extensions.end();
    }

    ~OpenGLTester() {
        cleanup();
    }
};

int main() {
    TestSuite suite("OpenGL Bindless Texture Support", true);

    OpenGLTester glTester;

    // Test 1: Initialize OpenGL context
    REGISTER_TEST(suite, "OpenGL Context Creation", "opengl",
                 "Create OpenGL context for testing") {
        if (glTester.initializeOpenGL()) {
            std::cout << "✅ OpenGL context created successfully" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Failed to create OpenGL context" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test basic OpenGL initialization");

    // Test 2: Check OpenGL version
    REGISTER_TEST(suite, "OpenGL Version Check", "opengl",
                 "Verify OpenGL version is sufficient for OurCraft") {
        std::string version = glTester.getOpenGLVersion();
        std::cout << "OpenGL Version: " << version << std::endl;
        std::cout << "OpenGL Vendor: " << glTester.getOpenGLVendor() << std::endl;
        std::cout << "OpenGL Renderer: " << glTester.getOpenGLRenderer() << std::endl;

        // Parse major and minor version
        if (version.find("4.6") != std::string::npos ||
            version.find("4.5") != std::string::npos ||
            version.find("4.4") != std::string::npos) {
            std::cout << "✅ OpenGL version is sufficient" << std::endl;
            TEST_PASS();
        } else if (version.find("4.") != std::string::npos) {
            std::cout << "⚠️  OpenGL 4.x detected but may have compatibility issues" << std::endl;
            return TestResult::WARNING;
        } else {
            std::cout << "❌ OpenGL version is too old (4.4+ required)" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check OpenGL version compatibility");

    // Test 3: Check bindless texture extension
    REGISTER_TEST(suite, "Bindless Texture Extension", "bindless",
                 "Check for GL_ARB_bindless_texture support") {
        bool bindlessSupported = glTester.checkExtensionSupport("GL_ARB_bindless_texture");

        if (bindlessSupported) {
            std::cout << "✅ GL_ARB_bindless_texture is supported" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ GL_ARB_bindless_texture is NOT supported" << std::endl;
            std::cout << "This is the main cause of the segfault!" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test the main extension causing the segfault");

    // Test 4: Check alternative extensions
    REGISTER_TEST(suite, "Alternative Texture Extensions", "bindless",
                 "Check for alternative texture handling extensions") {
        std::vector<std::string> alternativeExtensions = {
            "GL_NV_bindless_texture",
            "GL_EXT_texture_array",
            "GL_ARB_texture_storage",
            "GL_ARB_multi_bind"
        };

        bool hasAlternatives = false;
        std::vector<std::string> supportedAlternatives;

        for (const auto& ext : alternativeExtensions) {
            if (glTester.checkExtensionSupport(ext)) {
                std::cout << "✅ Alternative extension available: " << ext << std::endl;
                supportedAlternatives.push_back(ext);
                hasAlternatives = true;
            }
        }

        if (hasAlternatives) {
            std::cout << "Found " << supportedAlternatives.size() << " alternative extensions" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  No alternative texture extensions found" << std::endl;
            return TestResult::WARNING;
        }
    }, "Find alternative texture handling methods");

    // Test 5: GPU capability analysis
    REGISTER_TEST(suite, "GPU Capability Analysis", "bindless",
                 "Analyze GPU capabilities for bindless texture workarounds") {
        std::string renderer = glTester.getOpenGLRenderer();
        std::string vendor = glTester.getOpenGLVendor();

        std::cout << "GPU Analysis:" << std::endl;
        std::cout << "  Vendor: " << vendor << std::endl;
        std::cout << "  Renderer: " << renderer << std::endl;

        // Analyze based on GPU type
        bool isIntegratedIntel = (vendor.find("Intel") != std::string::npos) &&
                                (renderer.find("HD") != std::string::npos ||
                                 renderer.find("UHD") != std::string::npos ||
                                 renderer.find("Iris") != std::string::npos);

        bool isNVIDIA = vendor.find("NVIDIA") != std::string::npos;
        bool isAMD = vendor.find("AMD") != std::string::npos || vendor.find("ATI") != std::string::npos;

        if (isIntegratedIntel) {
            std::cout << "⚠️  Integrated Intel GPU detected" << std::endl;
            std::cout << "   - Bindless textures typically not supported" << std::endl;
            std::cout << "   - OurCraft needs fallback rendering path" << std::endl;
            return TestResult::WARNING;
        } else if (isNVIDIA) {
            std::cout << "✅ NVIDIA GPU detected - generally good bindless support" << std::endl;
            TEST_PASS();
        } else if (isAMD) {
            std::cout << "✅ AMD GPU detected - check driver version for bindless support" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  Unknown GPU vendor - bindless support uncertain" << std::endl;
            return TestResult::WARNING;
        }
    }, "Analyze GPU hardware for compatibility");

    // Test 6: Generate bindless workaround recommendations
    REGISTER_TEST(suite, "Bindless Workaround Recommendations", "bindless",
                 "Provide recommendations to fix bindless texture issues") {
        bool bindlessSupported = glTester.checkExtensionSupport("GL_ARB_bindless_texture");

        if (bindlessSupported) {
            std::cout << "✅ No workaround needed - bindless textures are supported" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "💡 BINDLESS TEXTURE WORKAROUND RECOMMENDATIONS:" << std::endl;
            std::cout << "==============================================" << std::endl << std::endl;

            std::cout << "🔴 ROOT CAUSE: GL_ARB_bindless_texture extension not supported" << std::endl;
            std::cout << "This is causing the 'Bindless texture extension not supported!' error" << std::endl << std::endl;

            std::cout << "🔧 IMMEDIATE FIXES:" << std::endl;
            std::cout << "1. Modify OurCraft source code to add fallback rendering path" << std::endl;
            std::cout << "2. Use traditional texture binding instead of bindless" << std::endl;
            std::cout << "3. Add runtime detection and graceful fallback" << std::endl << std::endl;

            std::cout << "📝 CODE CHANGES NEEDED:" << std::endl;
            std::cout << "- Check for bindless support before using glGetTextureHandleARB" << std::endl;
            std::cout << "- Implement traditional glBindTexture fallback" << std::endl;
            std::cout << "- Update shader code to use sampler2D instead of texture handles" << std::endl << std::endl;

            std::cout << "🔄 ALTERNATIVE SOLUTIONS:" << std::endl;
            std::cout << "1. Update GPU drivers (if possible)" << std::endl;
            std::cout << "2. Use discrete GPU instead of integrated (if available)" << std::endl;
            std::cout << "3. Reduce texture complexity in OurCraft settings" << std::endl;

            return TestResult::FAIL;
        }
    }, "Provide actionable bindless texture workarounds");

    // Run all tests
    suite.runAllTests();

    return 0;
}