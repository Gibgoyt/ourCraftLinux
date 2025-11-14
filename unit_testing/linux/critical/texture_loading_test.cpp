#include "../common/test_framework.h"
#include <fstream>
#include <vector>
#include <algorithm>

using namespace LinuxTestFramework;

// Texture validation helper
class TextureValidator {
public:
    struct TextureInfo {
        std::string path;
        std::string category;
        bool required;
        std::vector<std::string> expectedFormats;
    };

    static std::vector<TextureInfo> getCriticalTextures() {
        std::vector<TextureInfo> textures = {
            // From segfault: gl2d error with caustics.png
            {"assets/otherTextures/caustics.png", "effects", true, {"PNG"}},

            // Core game textures
            {"assets/defaultTexturePack/blocks/grass_block_side.png", "blocks", true, {"PNG"}},
            {"assets/defaultTexturePack/blocks/stone.png", "blocks", true, {"PNG"}},
            {"assets/defaultTexturePack/blocks/dirt.png", "blocks", true, {"PNG"}},

            // UI textures
            {"assets/gui/gui.png", "ui", false, {"PNG"}},
            {"assets/gui/inventory.png", "ui", false, {"PNG"}},

            // Player skin
            {"skins/default.png", "player", false, {"PNG"}},

            // PBR textures
            {"pbr/default_normal.png", "pbr", false, {"PNG"}},
            {"pbr/default_metallic.png", "pbr", false, {"PNG"}},
            {"pbr/default_roughness.png", "pbr", false, {"PNG"}}
        };

        return textures;
    }

    static bool validateImageHeader(const std::string& filepath) {
        std::ifstream file(filepath, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        // Check PNG signature
        if (Utils::endsWith(filepath, ".png")) {
            unsigned char pngSignature[8] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
            unsigned char fileHeader[8];

            file.read(reinterpret_cast<char*>(fileHeader), 8);

            for (int i = 0; i < 8; i++) {
                if (fileHeader[i] != pngSignature[i]) {
                    return false;
                }
            }
            return true;
        }

        // Check JPEG signature
        if (Utils::endsWith(filepath, ".jpg") || Utils::endsWith(filepath, ".jpeg")) {
            unsigned char jpegSignature[3] = {0xFF, 0xD8, 0xFF};
            unsigned char fileHeader[3];

            file.read(reinterpret_cast<char*>(fileHeader), 3);

            for (int i = 0; i < 3; i++) {
                if (fileHeader[i] != jpegSignature[i]) {
                    return false;
                }
            }
            return true;
        }

        return true; // Unknown format, assume valid
    }

    static size_t getFileSize(const std::string& filepath) {
        std::ifstream file(filepath, std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            return 0;
        }
        return file.tellg();
    }
};

int main() {
    TestSuite suite("Texture Loading Validation", true);

    #ifdef RESOURCES_PATH
        std::string resourcePath = std::string(RESOURCES_PATH);
    #else
        std::string resourcePath = "resources/";
    #endif

    auto criticalTextures = TextureValidator::getCriticalTextures();

    // Test 1: Check texture file existence
    REGISTER_TEST(suite, "Texture File Existence", "texture",
                 "Verify critical texture files exist") {
        bool allFound = true;
        std::vector<std::string> missingFiles;
        std::vector<std::string> foundFiles;

        for (const auto& texture : criticalTextures) {
            std::string fullPath = resourcePath + texture.path;

            if (!Utils::fileExists(fullPath)) {
                allFound = false;
                missingFiles.push_back(texture.path);

                if (texture.required) {
                    std::cout << "❌ REQUIRED texture missing: " << texture.path << std::endl;
                } else {
                    std::cout << "⚠️  Optional texture missing: " << texture.path << std::endl;
                }
            } else {
                foundFiles.push_back(texture.path);
                size_t fileSize = TextureValidator::getFileSize(fullPath);
                std::cout << "✅ Found: " << texture.path << " (" << Utils::formatBytes(fileSize) << ")" << std::endl;
            }
        }

        std::cout << std::endl << "Summary: " << foundFiles.size() << " found, "
                  << missingFiles.size() << " missing" << std::endl;

        if (allFound) {
            TEST_PASS();
        } else {
            // Check if any required textures are missing
            bool hasRequiredMissing = false;
            for (const auto& texture : criticalTextures) {
                if (texture.required && !Utils::fileExists(resourcePath + texture.path)) {
                    hasRequiredMissing = true;
                    break;
                }
            }

            if (hasRequiredMissing) {
                return TestResult::FAIL;
            } else {
                return TestResult::WARNING;
            }
        }
    }, "Check if texture files exist on filesystem");

    // Test 2: Validate image file headers
    REGISTER_TEST(suite, "Image File Header Validation", "texture",
                 "Verify texture files have valid image headers") {
        bool allValid = true;
        int validatedCount = 0;

        for (const auto& texture : criticalTextures) {
            std::string fullPath = resourcePath + texture.path;

            if (Utils::fileExists(fullPath)) {
                validatedCount++;

                if (TextureValidator::validateImageHeader(fullPath)) {
                    std::cout << "✅ " << texture.path << " - Valid image header" << std::endl;
                } else {
                    std::cout << "❌ " << texture.path << " - Invalid or corrupted image header" << std::endl;
                    allValid = false;
                }
            }
        }

        if (validatedCount == 0) {
            std::cout << "⚠️  No texture files found to validate" << std::endl;
            return TestResult::WARNING;
        }

        std::cout << "Validated " << validatedCount << " texture files" << std::endl;

        if (allValid) {
            TEST_PASS();
        } else {
            return TestResult::FAIL;
        }
    }, "Verify texture files are not corrupted");

    // Test 3: Check texture directory structure
    REGISTER_TEST(suite, "Texture Directory Structure", "texture",
                 "Verify texture directory structure is correct") {
        std::vector<std::string> requiredDirs = {
            "assets/",
            "assets/otherTextures/",
            "assets/defaultTexturePack/",
            "assets/defaultTexturePack/blocks/",
            "assets/gui/",
            "skins/",
            "pbr/"
        };

        bool allDirsExist = true;
        for (const auto& dir : requiredDirs) {
            std::string fullPath = resourcePath + dir;

            if (Utils::directoryExists(fullPath)) {
                auto files = Utils::listDirectory(fullPath);
                std::cout << "✅ " << dir << " (" << files.size() << " files)" << std::endl;
            } else {
                std::cout << "❌ Missing directory: " << dir << std::endl;
                allDirsExist = false;
            }
        }

        if (allDirsExist) {
            TEST_PASS();
        } else {
            return TestResult::FAIL;
        }
    }, "Check texture directory organization");

    // Test 4: Scan for additional textures
    REGISTER_TEST(suite, "Additional Texture Discovery", "texture",
                 "Discover and catalog additional texture files") {
        std::vector<std::string> searchPaths = {
            resourcePath + "assets/",
            resourcePath + "skins/",
            resourcePath + "pbr/"
        };

        int totalTextures = 0;
        std::vector<std::string> textureExtensions = {".png", ".jpg", ".jpeg", ".bmp", ".tga"};

        for (const auto& searchPath : searchPaths) {
            if (Utils::directoryExists(searchPath)) {
                // This is a simplified version - in a real implementation you'd do recursive directory traversal
                auto files = Utils::listDirectory(searchPath);
                int pathTextureCount = 0;

                for (const auto& file : files) {
                    for (const auto& ext : textureExtensions) {
                        if (Utils::endsWith(file, ext)) {
                            pathTextureCount++;
                            totalTextures++;
                            break;
                        }
                    }
                }

                if (pathTextureCount > 0) {
                    std::cout << "Found " << pathTextureCount << " textures in " << searchPath << std::endl;
                }
            }
        }

        std::cout << "Total texture files discovered: " << totalTextures << std::endl;

        if (totalTextures > 0) {
            TEST_PASS();
        } else {
            std::cout << "⚠️  No texture files found - this may indicate missing texture pack" << std::endl;
            return TestResult::WARNING;
        }
    }, "Find and count all texture files");

    // Test 5: Generate missing texture placeholders
    REGISTER_TEST(suite, "Generate Texture Recommendations", "texture",
                 "Provide guidance for missing texture files") {
        std::vector<std::string> requiredMissing;
        std::vector<std::string> optionalMissing;

        for (const auto& texture : criticalTextures) {
            std::string fullPath = resourcePath + texture.path;
            if (!Utils::fileExists(fullPath)) {
                if (texture.required) {
                    requiredMissing.push_back(texture.path);
                } else {
                    optionalMissing.push_back(texture.path);
                }
            }
        }

        if (requiredMissing.empty() && optionalMissing.empty()) {
            std::cout << "✅ No missing texture files - all critical textures found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "💡 TEXTURE FILE RECOMMENDATIONS:" << std::endl;
            std::cout << "================================" << std::endl << std::endl;

            if (!requiredMissing.empty()) {
                std::cout << "🔴 CRITICAL - Create these required texture files:" << std::endl;
                for (const auto& texture : requiredMissing) {
                    std::cout << "  - " << resourcePath << texture << std::endl;
                }
                std::cout << std::endl;
            }

            if (!optionalMissing.empty()) {
                std::cout << "🟡 OPTIONAL - Consider creating these texture files:" << std::endl;
                for (const auto& texture : optionalMissing) {
                    std::cout << "  - " << resourcePath << texture << std::endl;
                }
                std::cout << std::endl;
            }

            std::cout << "💡 QUICK FIX OPTIONS:" << std::endl;
            std::cout << "1. Download from texture pack or asset repository" << std::endl;
            std::cout << "2. Create simple placeholder images (e.g., solid color PNG)" << std::endl;
            std::cout << "3. Use online texture generators" << std::endl;
            std::cout << "4. Copy similar textures and rename" << std::endl << std::endl;

            std::cout << "🔧 Generate placeholder caustics.png (the segfault trigger):" << std::endl;
            std::cout << "   convert -size 256x256 gradient:blue-cyan " << resourcePath << "assets/otherTextures/caustics.png" << std::endl;

            if (!requiredMissing.empty()) {
                return TestResult::FAIL;
            } else {
                return TestResult::WARNING;
            }
        }
    }, "Provide actionable texture file recommendations");

    // Run all tests
    suite.runAllTests();

    return 0;
}