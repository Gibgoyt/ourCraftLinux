#include "../common/test_framework.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <fstream>

using namespace LinuxTestFramework;

class AssimpTester {
private:
    Assimp::Importer importer;

public:
    std::string getAssimpVersion() {
        // Use simple string-based version
        return "5.x (Arch Linux)";
    }

    std::vector<std::string> getSupportedFormats() {
        std::vector<std::string> formats;

        aiString extensions;
        importer.GetExtensionList(extensions);

        // Parse the extension list
        std::string extStr(extensions.C_Str());
        std::stringstream ss(extStr);
        std::string format;

        while (std::getline(ss, format, ';')) {
            if (!format.empty()) {
                formats.push_back(format);
            }
        }

        return formats;
    }

    bool testModelLoading(const std::string& modelPath) {
        if (!Utils::fileExists(modelPath)) {
            std::cout << "❌ Model file not found: " << modelPath << std::endl;
            return false;
        }

        std::cout << "Testing model: " << modelPath << std::endl;

        const aiScene* scene = importer.ReadFile(modelPath,
            aiProcess_Triangulate |
            aiProcess_FlipUVs |
            aiProcess_CalcTangentSpace |
            aiProcess_GenSmoothNormals);

        if (!scene) {
            std::cout << "❌ Failed to load model: " << importer.GetErrorString() << std::endl;
            return false;
        }

        if (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) {
            std::cout << "⚠️  Model loaded but marked as incomplete" << std::endl;
        }

        if (!scene->mRootNode) {
            std::cout << "❌ Model has no root node" << std::endl;
            return false;
        }

        std::cout << "✅ Model loaded successfully" << std::endl;
        std::cout << "  Meshes: " << scene->mNumMeshes << std::endl;
        std::cout << "  Materials: " << scene->mNumMaterials << std::endl;
        std::cout << "  Textures: " << scene->mNumTextures << std::endl;
        std::cout << "  Animations: " << scene->mNumAnimations << std::endl;

        // Validate meshes
        for (unsigned int i = 0; i < scene->mNumMeshes; i++) {
            const aiMesh* mesh = scene->mMeshes[i];
            std::cout << "  Mesh " << i << ": " << mesh->mNumVertices << " vertices, "
                      << mesh->mNumFaces << " faces" << std::endl;

            if (mesh->mNumVertices == 0) {
                std::cout << "  ⚠️  Mesh " << i << " has no vertices" << std::endl;
            }

            if (!mesh->HasPositions()) {
                std::cout << "  ⚠️  Mesh " << i << " has no position data" << std::endl;
            }

            if (mesh->HasNormals()) {
                std::cout << "  ✅ Mesh " << i << " has normals" << std::endl;
            }

            if (mesh->HasTextureCoords(0)) {
                std::cout << "  ✅ Mesh " << i << " has texture coordinates" << std::endl;
            }
        }

        return true;
    }

    bool validateGLTFSupport() {
        auto formats = getSupportedFormats();
        bool hasGltf = false;
        bool hasGlb = false;

        for (const auto& format : formats) {
            if (format.find(".gltf") != std::string::npos) hasGltf = true;
            if (format.find(".glb") != std::string::npos) hasGlb = true;
        }

        std::cout << "GLTF support: " << (hasGltf ? "✅" : "❌") << std::endl;
        std::cout << "GLB support: " << (hasGlb ? "✅" : "❌") << std::endl;

        return hasGltf && hasGlb;
    }

    size_t getModelFileSize(const std::string& modelPath) {
        std::ifstream file(modelPath, std::ios::binary | std::ios::ate);
        if (file.is_open()) {
            return file.tellg();
        }
        return 0;
    }
};

int main() {
    TestSuite suite("Assimp 3D Model Loading", true);

    AssimpTester assimpTester;

    // Test 1: Assimp library availability
    REGISTER_TEST(suite, "Assimp Library Availability", "library",
                 "Check if Assimp library is properly installed") {
        bool libFound = Utils::checkLibraryAvailable("libassimp.so");

        if (libFound) {
            std::cout << "✅ Assimp shared library found" << std::endl;
            std::cout << "Version info: " << assimpTester.getAssimpVersion() << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Assimp shared library not found" << std::endl;
            std::cout << "Install with: sudo apt install libassimp-dev" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check Assimp library installation");

    // Test 2: Supported file formats
    REGISTER_TEST(suite, "Supported File Formats", "formats",
                 "Verify Assimp supports required 3D model formats") {
        auto formats = assimpTester.getSupportedFormats();

        std::cout << "Supported formats (" << formats.size() << " total):" << std::endl;

        // Show first 10 formats for brevity
        for (size_t i = 0; i < std::min(formats.size(), size_t(10)); ++i) {
            std::cout << "  " << formats[i] << std::endl;
        }

        if (formats.size() > 10) {
            std::cout << "  ... and " << (formats.size() - 10) << " more" << std::endl;
        }

        if (!formats.empty()) {
            TEST_PASS();
        } else {
            std::cout << "❌ No supported formats found" << std::endl;
            return TestResult::FAIL;
        }
    }, "List supported 3D model formats");

    // Test 3: GLTF/GLB format support
    REGISTER_TEST(suite, "GLTF Format Support", "gltf",
                 "Verify GLTF/GLB format support (used by OurCraft)") {
        if (assimpTester.validateGLTFSupport()) {
            std::cout << "✅ GLTF/GLB formats are supported" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ GLTF/GLB formats not supported - OurCraft may fail to load models" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check GLTF and GLB format support");

    // Test 4: Model directory check
    REGISTER_TEST(suite, "Model Directory Check", "directory",
                 "Verify OurCraft model directory and files") {
        std::vector<std::string> modelPaths = {
            "models/",
            "../models/",
            "../../models/"
        };

        std::string foundModelDir;
        for (const auto& path : modelPaths) {
            if (Utils::directoryExists(path)) {
                foundModelDir = path;
                break;
            }
        }

        if (!foundModelDir.empty()) {
            auto modelFiles = Utils::listDirectory(foundModelDir);
            std::cout << "✅ Model directory found: " << foundModelDir << std::endl;
            std::cout << "Model files (" << modelFiles.size() << " total):" << std::endl;

            int glbCount = 0;
            for (const auto& file : modelFiles) {
                if (Utils::endsWith(file, ".glb")) {
                    glbCount++;
                    std::cout << "  " << file << std::endl;
                }
            }

            if (glbCount > 0) {
                std::cout << "✅ Found " << glbCount << " GLB model files" << std::endl;
                TEST_PASS();
            } else {
                std::cout << "⚠️  No GLB model files found" << std::endl;
                return TestResult::WARNING;
            }
        } else {
            std::cout << "⚠️  Model directory not found" << std::endl;
            return TestResult::WARNING;
        }
    }, "Find and validate model directory");

    // Test 5: Test model loading
    REGISTER_TEST(suite, "Model Loading Test", "loading",
                 "Test loading of critical OurCraft models") {
        std::vector<std::string> testModels = {
            "models/human.glb",
            "../models/human.glb",
            "../../models/human.glb"
        };

        bool modelLoaded = false;
        for (const auto& modelPath : testModels) {
            if (Utils::fileExists(modelPath)) {
                size_t fileSize = assimpTester.getModelFileSize(modelPath);
                std::cout << "Model size: " << Utils::formatBytes(fileSize) << std::endl;

                if (assimpTester.testModelLoading(modelPath)) {
                    modelLoaded = true;
                    break;
                }
            }
        }

        if (modelLoaded) {
            TEST_PASS();
        } else {
            std::cout << "⚠️  No test models found or loading failed" << std::endl;
            std::cout << "This may cause issues with OurCraft character rendering" << std::endl;
            return TestResult::WARNING;
        }
    }, "Test actual model loading functionality");

    // Test 6: Animation support
    REGISTER_TEST(suite, "Animation Support", "animation",
                 "Test animation loading capabilities") {
        // Try to find any model with animations
        std::vector<std::string> animationTestPaths = {
            "models/human.glb",
            "../models/human.glb",
            "models/goblin.glb",
            "../models/goblin.glb"
        };

        bool animationSupported = false;

        for (const auto& path : animationTestPaths) {
            if (Utils::fileExists(path)) {
                std::cout << "Testing animations in: " << path << std::endl;

                Assimp::Importer importer;
                const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate);

                if (scene && scene->mNumAnimations > 0) {
                    std::cout << "✅ Found " << scene->mNumAnimations << " animations" << std::endl;
                    for (unsigned int i = 0; i < scene->mNumAnimations; i++) {
                        const aiAnimation* anim = scene->mAnimations[i];
                        std::cout << "  Animation " << i << ": " << anim->mName.C_Str()
                                  << " (" << anim->mDuration << " ticks, " << anim->mTicksPerSecond << " tps)" << std::endl;
                    }
                    animationSupported = true;
                    break;
                } else if (scene) {
                    std::cout << "Model loaded but has no animations" << std::endl;
                }
            }
        }

        if (animationSupported) {
            std::cout << "✅ Animation loading supported" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  No animated models found or animation not supported" << std::endl;
            return TestResult::WARNING;
        }
    }, "Test animation loading capabilities");

    // Test 7: Memory and performance test
    REGISTER_TEST(suite, "Performance Test", "performance",
                 "Test model loading performance and memory usage") {
        std::vector<std::string> testPaths = {
            "models/human.glb",
            "../models/human.glb"
        };

        for (const auto& path : testPaths) {
            if (Utils::fileExists(path)) {
                auto startTime = std::chrono::high_resolution_clock::now();

                // Load model multiple times to test performance
                bool success = true;
                for (int i = 0; i < 5; i++) {
                    if (!assimpTester.testModelLoading(path)) {
                        success = false;
                        break;
                    }
                }

                auto endTime = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

                if (success) {
                    std::cout << "✅ Loaded model 5 times in " << duration.count() << "ms" << std::endl;
                    std::cout << "Average load time: " << (duration.count() / 5.0) << "ms per model" << std::endl;

                    if (duration.count() < 1000) {
                        std::cout << "✅ Good loading performance" << std::endl;
                        TEST_PASS();
                    } else {
                        std::cout << "⚠️  Model loading seems slow" << std::endl;
                        return TestResult::WARNING;
                    }
                } else {
                    std::cout << "❌ Model loading failed during performance test" << std::endl;
                    return TestResult::FAIL;
                }
                break;
            }
        }

        std::cout << "⚠️  No models available for performance testing" << std::endl;
        return TestResult::WARNING;
    }, "Test model loading performance");

    // Run all tests
    suite.runAllTests();

    return 0;
}