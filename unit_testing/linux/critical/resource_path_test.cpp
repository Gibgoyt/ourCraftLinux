#include "../common/test_framework.h"
#include <iostream>
#include <filesystem>

using namespace LinuxTestFramework;

// This test specifically addresses the segfault by checking resource paths
int main() {
    TestSuite suite("Critical Resource Path Validation", true);

    // Test 1: Validate RESOURCES_PATH macro
    REGISTER_TEST(suite, "RESOURCES_PATH Validation", "critical",
                 "Verify that RESOURCES_PATH macro is defined and points to existing directory") {
        return OurCraftHelpers::validateResourcePath();
    }, "Check if RESOURCES_PATH is properly configured");

    // Test 2: Check shader directory structure
    REGISTER_TEST(suite, "Shader Directory Structure", "critical",
                 "Verify shader directories and subdirectories exist") {
        #ifdef RESOURCES_PATH
            std::string shaderPath = std::string(RESOURCES_PATH) + "shaders/";
        #else
            std::string shaderPath = "resources/shaders/";
        #endif

        ASSERT_DIR_EXISTS(shaderPath);

        // Check critical shader subdirectories
        std::vector<std::string> shaderDirs = {
            "skyBox", "rendering", "postprocess"
        };

        for (const auto& dir : shaderDirs) {
            std::string fullPath = shaderPath + dir;
            if (!Utils::directoryExists(fullPath)) {
                std::cout << "Missing shader directory: " << fullPath << std::endl;
                return TestResult::FAIL;
            }
        }

        TEST_PASS();
    }, "Verify all shader directories exist");

    // Test 3: Check missing shader files
    REGISTER_TEST(suite, "Missing Shader Files", "critical",
                 "Identify missing shader files causing segfault") {
        auto missingShaders = OurCraftHelpers::findMissingShaders();

        if (missingShaders.empty()) {
            std::cout << "✅ All critical shader files found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Missing shader files:" << std::endl;
            for (const auto& shader : missingShaders) {
                std::cout << "  - " << shader << std::endl;
            }
            return TestResult::FAIL;
        }
    }, "Find missing shader files from segfault");

    // Test 4: Check texture directories
    REGISTER_TEST(suite, "Texture Directory Structure", "critical",
                 "Verify texture directories exist") {
        #ifdef RESOURCES_PATH
            std::string assetsPath = std::string(RESOURCES_PATH) + "assets/";
            std::string otherTexturesPath = assetsPath + "otherTextures/";
        #else
            std::string assetsPath = "resources/assets/";
            std::string otherTexturesPath = assetsPath + "otherTextures/";
        #endif

        ASSERT_DIR_EXISTS(assetsPath);
        ASSERT_DIR_EXISTS(otherTexturesPath);

        TEST_PASS();
    }, "Check texture directory structure");

    // Test 5: Check missing texture files
    REGISTER_TEST(suite, "Missing Texture Files", "critical",
                 "Identify missing texture files causing segfault") {
        auto missingTextures = OurCraftHelpers::findMissingTextures();

        if (missingTextures.empty()) {
            std::cout << "✅ All critical texture files found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Missing texture files:" << std::endl;
            for (const auto& texture : missingTextures) {
                std::cout << "  - " << texture << std::endl;
            }
            return TestResult::FAIL;
        }
    }, "Find missing texture files from segfault");

    // Test 6: Check model directory and files
    REGISTER_TEST(suite, "3D Model Files", "critical",
                 "Verify 3D model files exist") {
        #ifdef RESOURCES_PATH
            std::string modelPath = std::string(RESOURCES_PATH) + "../models/";
        #else
            std::string modelPath = "models/";
        #endif

        // Check if models directory exists
        if (Utils::directoryExists(modelPath)) {
            std::cout << "✅ Models directory found: " << modelPath << std::endl;

            auto missingModels = OurCraftHelpers::findMissing3DModels();
            if (missingModels.empty()) {
                std::cout << "✅ All critical 3D model files found" << std::endl;
                TEST_PASS();
            } else {
                std::cout << "⚠️  Missing 3D model files:" << std::endl;
                for (const auto& model : missingModels) {
                    std::cout << "  - " << model << std::endl;
                }
                return TestResult::WARNING;
            }
        } else {
            std::cout << "❌ Models directory not found: " << modelPath << std::endl;
            return TestResult::FAIL;
        }
    }, "Check 3D model file availability");

    // Test 7: Check audio directories
    REGISTER_TEST(suite, "Audio Directory Structure", "critical",
                 "Verify audio directories exist") {
        #ifdef RESOURCES_PATH
            std::string soundsPath = std::string(RESOURCES_PATH) + "sounds/";
            std::string musicPath = std::string(RESOURCES_PATH) + "music/";
        #else
            std::string soundsPath = "resources/sounds/";
            std::string musicPath = "resources/music/";
        #endif

        bool soundsExist = Utils::directoryExists(soundsPath);
        bool musicExists = Utils::directoryExists(musicPath);

        if (soundsExist && musicExists) {
            std::cout << "✅ Audio directories found" << std::endl;
            TEST_PASS();
        } else {
            if (!soundsExist) {
                std::cout << "⚠️  Sounds directory not found: " << soundsPath << std::endl;
            }
            if (!musicExists) {
                std::cout << "⚠️  Music directory not found: " << musicPath << std::endl;
            }
            return TestResult::WARNING;
        }
    }, "Check audio directory structure");

    // Test 8: Generate missing files recommendations
    REGISTER_TEST(suite, "Generate Recommendations", "critical",
                 "Generate recommendations for fixing missing files") {
        std::cout << std::endl << Colors::BOLD << Colors::YELLOW <<
            "RECOMMENDATIONS TO FIX SEGFAULT:" << Colors::RESET << std::endl;
        std::cout << "================================" << std::endl;

        auto missingShaders = OurCraftHelpers::findMissingShaders();
        auto missingTextures = OurCraftHelpers::findMissingTextures();

        if (!missingShaders.empty() || !missingTextures.empty()) {
            std::cout << Colors::RED << "CRITICAL FIXES NEEDED:" << Colors::RESET << std::endl << std::endl;

            if (!missingShaders.empty()) {
                std::cout << "1. Missing Shader Files:" << std::endl;
                for (const auto& shader : missingShaders) {
                    std::cout << "   - Create or restore: " << shader << std::endl;
                }
                std::cout << "   💡 These shaders are essential for rendering!" << std::endl << std::endl;
            }

            if (!missingTextures.empty()) {
                std::cout << "2. Missing Texture Files:" << std::endl;
                for (const auto& texture : missingTextures) {
                    std::cout << "   - Create or restore: " << texture << std::endl;
                }
                std::cout << "   💡 Consider using placeholder textures if originals unavailable" << std::endl << std::endl;
            }

            std::cout << Colors::BLUE << "IMMEDIATE ACTIONS:" << Colors::RESET << std::endl;
            std::cout << "1. Check git repository for missing files: git status" << std::endl;
            std::cout << "2. Restore from backup if available" << std::endl;
            std::cout << "3. Create minimal placeholder files to prevent segfault" << std::endl;
            std::cout << "4. Verify RESOURCES_PATH in CMakeLists.txt" << std::endl;

            return TestResult::FAIL;
        } else {
            std::cout << Colors::GREEN << "✅ No critical missing files detected" << Colors::RESET << std::endl;
            std::cout << "Resource paths appear to be correctly configured." << std::endl;
            TEST_PASS();
        }
    }, "Provide actionable recommendations");

    // Run all tests
    suite.runAllTests();

    // Display system information
    std::cout << std::endl;
    displaySystemInformation();

    return (suite.getTestCount() > 0) ? 0 : 1;
}