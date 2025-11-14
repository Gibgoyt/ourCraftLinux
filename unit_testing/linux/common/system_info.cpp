#include "test_framework.h"
#include <iostream>
#include <fstream>
#include <sstream>

namespace LinuxTestFramework {
namespace OurCraftHelpers {

    TestResult validateResourcePath() {
        // Check if RESOURCES_PATH is defined and points to valid directory
        #ifdef RESOURCES_PATH
            std::string resourcePath = RESOURCES_PATH;
            std::cout << "RESOURCES_PATH defined as: " << resourcePath << std::endl;

            if (Utils::directoryExists(resourcePath)) {
                std::cout << "✅ Resources directory exists" << std::endl;
                return TestResult::PASS;
            } else {
                std::cout << "❌ Resources directory not found: " << resourcePath << std::endl;
                return TestResult::FAIL;
            }
        #else
            std::cout << "❌ RESOURCES_PATH not defined in build configuration" << std::endl;
            return TestResult::FAIL;
        #endif
    }

    std::vector<std::string> findMissingShaders() {
        std::vector<std::string> missingShaders;

        #ifdef RESOURCES_PATH
            std::string shaderPath = std::string(RESOURCES_PATH) + "shaders/";
        #else
            std::string shaderPath = "resources/shaders/";
        #endif

        // List of critical shaders from the segfault output
        std::vector<std::string> requiredShaders = {
            "skyBox/hdrToCubeMap.vert",
            "skyBox/skyBox.vert",
            "skyBox/sun.vert",
            "rendering/defaultShader.vert",
            "rendering/defaultShader.frag",
            "rendering/zpass.vert",
            "rendering/blockEntity.vert",
            "rendering/blockEntity.frag"
        };

        for (const auto& shader : requiredShaders) {
            std::string fullPath = shaderPath + shader;
            if (!Utils::fileExists(fullPath)) {
                missingShaders.push_back(fullPath);
            }
        }

        return missingShaders;
    }

    std::vector<std::string> findMissingTextures() {
        std::vector<std::string> missingTextures;

        #ifdef RESOURCES_PATH
            std::string texturePath = std::string(RESOURCES_PATH) + "assets/otherTextures/";
        #else
            std::string texturePath = "resources/assets/otherTextures/";
        #endif

        // Critical texture from segfault output
        std::vector<std::string> requiredTextures = {
            "caustics.png"
        };

        for (const auto& texture : requiredTextures) {
            std::string fullPath = texturePath + texture;
            if (!Utils::fileExists(fullPath)) {
                missingTextures.push_back(fullPath);
            }
        }

        return missingTextures;
    }

    std::vector<std::string> findMissing3DModels() {
        std::vector<std::string> missingModels;

        #ifdef RESOURCES_PATH
            std::string modelPath = std::string(RESOURCES_PATH) + "../models/";
        #else
            std::string modelPath = "models/";
        #endif

        // Critical 3D models
        std::vector<std::string> requiredModels = {
            "human.glb",
            "pig.glb",
            "cat.glb"
        };

        for (const auto& model : requiredModels) {
            std::string fullPath = modelPath + model;
            if (!Utils::fileExists(fullPath)) {
                missingModels.push_back(fullPath);
            }
        }

        return missingModels;
    }

    TestResult checkBindlessTextureSupport() {
        // This would require OpenGL context initialization
        // For now, we'll check if the system likely supports it
        std::string gpuInfo = Utils::getGPUInfo();

        // Check for modern GPU vendors
        if (gpuInfo.find("NVIDIA") != std::string::npos ||
            gpuInfo.find("AMD") != std::string::npos ||
            gpuInfo.find("Intel") != std::string::npos) {

            std::cout << "GPU detected: " << gpuInfo << std::endl;

            // Check for integrated Intel graphics (often don't support bindless)
            if (gpuInfo.find("Intel") != std::string::npos &&
                (gpuInfo.find("HD") != std::string::npos || gpuInfo.find("UHD") != std::string::npos)) {
                std::cout << "⚠️  Integrated Intel graphics detected - bindless textures may not be supported" << std::endl;
                return TestResult::WARNING;
            }

            return TestResult::PASS;
        }

        std::cout << "❌ Unable to detect GPU or unsupported GPU" << std::endl;
        return TestResult::FAIL;
    }

    TestResult checkOpenGLVersion() {
        // Check Mesa version which is a good indicator of OpenGL support
        std::string glxInfo = Utils::executeCommand("glxinfo 2>/dev/null | grep 'OpenGL version'");

        if (!glxInfo.empty()) {
            std::cout << "OpenGL info: " << glxInfo << std::endl;

            // Parse version
            if (glxInfo.find("4.6") != std::string::npos ||
                glxInfo.find("4.5") != std::string::npos ||
                glxInfo.find("4.4") != std::string::npos) {
                return TestResult::PASS;
            } else if (glxInfo.find("4.") != std::string::npos) {
                std::cout << "⚠️  OpenGL 4.x detected but may be below 4.4" << std::endl;
                return TestResult::WARNING;
            } else {
                std::cout << "❌ OpenGL version appears to be below 4.0" << std::endl;
                return TestResult::FAIL;
            }
        }

        std::cout << "❌ Unable to query OpenGL version (glxinfo not available)" << std::endl;
        return TestResult::FAIL;
    }

    std::vector<std::string> getSupportedOpenGLExtensions() {
        std::string extensions = Utils::executeCommand("glxinfo 2>/dev/null | grep 'OpenGL extensions'");
        std::vector<std::string> extList;

        if (!extensions.empty()) {
            std::stringstream ss(extensions);
            std::string ext;
            while (ss >> ext) {
                if (ext.find("GL_") == 0) {
                    extList.push_back(ext);
                }
            }
        }

        return extList;
    }

    TestResult checkALSADevices() {
        // Check if ALSA devices exist
        if (Utils::directoryExists("/proc/asound")) {
            std::string devices = Utils::executeCommand("cat /proc/asound/cards 2>/dev/null");
            if (!devices.empty()) {
                std::cout << "ALSA devices found:" << std::endl << devices << std::endl;
                return TestResult::PASS;
            } else {
                std::cout << "⚠️  ALSA system present but no cards detected" << std::endl;
                return TestResult::WARNING;
            }
        }

        std::cout << "❌ ALSA system not available" << std::endl;
        return TestResult::FAIL;
    }

    TestResult checkRaudioBackend() {
        // Check if we can find the raudio source files
        std::vector<std::string> raudioPaths = {
            "thirdparty/raudio/src/raudio.c",
            "../thirdparty/raudio/src/raudio.c"
        };

        for (const auto& path : raudioPaths) {
            if (Utils::fileExists(path)) {
                std::cout << "✅ raudio source found: " << path << std::endl;
                return TestResult::PASS;
            }
        }

        std::cout << "❌ raudio source files not found" << std::endl;
        return TestResult::FAIL;
    }

    TestResult checkAssimp() {
        return Utils::checkLibraryAvailable("libassimp.so") ? TestResult::PASS : TestResult::FAIL;
    }

    TestResult checkGLFW() {
        return Utils::checkLibraryAvailable("libglfw.so") ? TestResult::PASS : TestResult::FAIL;
    }

    TestResult checkENet() {
        return Utils::checkLibraryAvailable("libenet.so") ? TestResult::PASS : TestResult::FAIL;
    }

    TestResult checkFastNoise() {
        // FastNoise is usually compiled statically, so check for header files
        std::vector<std::string> fastNoisePaths = {
            "thirdparty/FastNoise/FastNoise.h",
            "thirdparty/FastNoise2/include/FastNoise/FastNoise.h"
        };

        for (const auto& path : fastNoisePaths) {
            if (Utils::fileExists(path)) {
                return TestResult::PASS;
            }
        }

        return TestResult::FAIL;
    }

} // namespace OurCraftHelpers

// System Information Display Function
void displaySystemInformation() {
    std::cout << Colors::BOLD << Colors::BLUE <<
        "SYSTEM INFORMATION" << Colors::RESET << std::endl;
    std::cout << "==================" << std::endl;

    std::cout << Colors::YELLOW << "OS:       " << Colors::RESET << Utils::getOSInfo() << std::endl;
    std::cout << Colors::YELLOW << "CPU:      " << Colors::RESET << Utils::getCPUInfo() << std::endl;
    std::cout << Colors::YELLOW << "Memory:   " << Colors::RESET << Utils::getMemoryInfo() << std::endl;
    std::cout << Colors::YELLOW << "GPU:      " << Colors::RESET << Utils::getGPUInfo() << std::endl;

    std::cout << std::endl << Colors::BOLD << "AUDIO DEVICES:" << Colors::RESET << std::endl;
    std::cout << Utils::getAudioInfo() << std::endl;
}

} // namespace LinuxTestFramework