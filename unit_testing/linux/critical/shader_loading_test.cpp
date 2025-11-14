#include "../common/test_framework.h"
#include <fstream>
#include <vector>
#include <map>
#include <algorithm>
#include <sstream>

using namespace LinuxTestFramework;

// Shader validation helper
class ShaderValidator {
public:
    struct ShaderInfo {
        std::string path;
        std::string type; // "vertex", "fragment", "geometry", etc.
        bool required;
        std::vector<std::string> expectedUniforms;
    };

    static std::vector<ShaderInfo> getCriticalShaders() {
        std::vector<ShaderInfo> shaders = {
            // Sky rendering shaders (causing errors in segfault)
            {"skyBox/hdrToCubeMap.vert", "vertex", true,
             {"u_lightPos", "u_color1", "u_color2", "u_groundColor", "u_g", "u_useGround", "u_viewProjection", "u_noSun"}},
            {"skyBox/hdrToCubeMap.frag", "fragment", true,
             {"u_equirectangularMap", "u_viewProjection", "u_environmentMap", "u_sampleQuality", "u_roughness", "u_sampleCount"}},
            {"skyBox/skyBox.vert", "vertex", true,
             {"u_viewProjection", "u_sunPos", "u_blend", "u_rotation1", "u_rotation2"}},
            {"skyBox/skyBox.frag", "fragment", true, {}},
            {"skyBox/sun.vert", "vertex", true,
             {"u_modelViewProjectionMatrix", "u_sunset", "u_colorMultiplier"}},
            {"skyBox/sun.frag", "fragment", true, {}},

            // Core rendering shaders
            {"rendering/defaultShader.vert", "vertex", true, {}},
            {"rendering/defaultShader.frag", "fragment", true, {}},
            {"rendering/zpass.vert", "vertex", true, {}},
            {"rendering/zpass.frag", "fragment", false, {}},
            {"rendering/blockEntity.vert", "vertex", true, {}},
            {"rendering/blockEntity.frag", "fragment", true, {}},

            // Post-processing shaders
            {"postprocess/blur.vert", "vertex", false, {}},
            {"postprocess/blur.frag", "fragment", false, {}},
            {"postprocess/bloom.vert", "vertex", false, {}},
            {"postprocess/bloom.frag", "fragment", false, {}}
        };

        return shaders;
    }

    static bool validateShaderSyntax(const std::string& filepath) {
        std::ifstream file(filepath);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        bool hasVersion = false;
        bool hasMain = false;

        while (std::getline(file, line)) {
            // Remove leading whitespace
            line.erase(0, line.find_first_not_of(" \t"));

            // Check for version directive
            if (line.find("#version") == 0) {
                hasVersion = true;
            }

            // Check for main function
            if (line.find("void main") != std::string::npos) {
                hasMain = true;
            }
        }

        return hasVersion && hasMain;
    }

    static std::vector<std::string> findUniforms(const std::string& filepath) {
        std::vector<std::string> uniforms;
        std::ifstream file(filepath);
        if (!file.is_open()) {
            return uniforms;
        }

        std::string line;
        while (std::getline(file, line)) {
            // Look for uniform declarations
            if (line.find("uniform") != std::string::npos) {
                // Extract uniform name
                std::size_t pos = line.find("uniform");
                std::string remaining = line.substr(pos + 7); // Skip "uniform"

                // Find the variable name (third token usually)
                std::stringstream ss(remaining);
                std::string type, name;
                if (ss >> type >> name) {
                    // Remove semicolon if present
                    if (!name.empty() && name.back() == ';') {
                        name.pop_back();
                    }
                    uniforms.push_back(name);
                }
            }
        }

        return uniforms;
    }
};

int main() {
    TestSuite suite("Shader Loading Validation", true);

    #ifdef RESOURCES_PATH
        std::string shaderBasePath = std::string(RESOURCES_PATH) + "shaders/";
    #else
        std::string shaderBasePath = "resources/shaders/";
    #endif

    auto criticalShaders = ShaderValidator::getCriticalShaders();

    // Test 1: Check shader file existence
    REGISTER_TEST(suite, "Shader File Existence", "shader",
                 "Verify all critical shader files exist") {
        bool allFound = true;
        std::vector<std::string> missingFiles;

        for (const auto& shader : criticalShaders) {
            std::string fullPath = shaderBasePath + shader.path;

            if (!Utils::fileExists(fullPath)) {
                allFound = false;
                missingFiles.push_back(shader.path);

                if (shader.required) {
                    std::cout << "❌ REQUIRED shader missing: " << shader.path << std::endl;
                } else {
                    std::cout << "⚠️  Optional shader missing: " << shader.path << std::endl;
                }
            } else {
                std::cout << "✅ Found: " << shader.path << std::endl;
            }
        }

        if (allFound) {
            TEST_PASS();
        } else {
            std::cout << std::endl << "Missing " << missingFiles.size() << " shader files" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check if shader files exist on filesystem");

    // Test 2: Validate shader syntax
    REGISTER_TEST(suite, "Shader Syntax Validation", "shader",
                 "Basic syntax validation for existing shaders") {
        bool allValid = true;
        int validatedCount = 0;

        for (const auto& shader : criticalShaders) {
            std::string fullPath = shaderBasePath + shader.path;

            if (Utils::fileExists(fullPath)) {
                validatedCount++;

                if (ShaderValidator::validateShaderSyntax(fullPath)) {
                    std::cout << "✅ " << shader.path << " - Valid syntax" << std::endl;
                } else {
                    std::cout << "❌ " << shader.path << " - Invalid syntax (missing #version or main())" << std::endl;
                    allValid = false;
                }
            }
        }

        if (validatedCount == 0) {
            std::cout << "⚠️  No shader files found to validate" << std::endl;
            return TestResult::WARNING;
        }

        std::cout << "Validated " << validatedCount << " shader files" << std::endl;

        if (allValid) {
            TEST_PASS();
        } else {
            return TestResult::FAIL;
        }
    }, "Verify shader files have valid GLSL syntax");

    // Test 3: Check uniform declarations
    REGISTER_TEST(suite, "Shader Uniform Validation", "shader",
                 "Verify critical uniform declarations in shaders") {
        int checkedShaders = 0;
        int uniformIssues = 0;

        for (const auto& shader : criticalShaders) {
            std::string fullPath = shaderBasePath + shader.path;

            if (Utils::fileExists(fullPath) && !shader.expectedUniforms.empty()) {
                checkedShaders++;
                std::cout << "Checking uniforms in: " << shader.path << std::endl;

                auto foundUniforms = ShaderValidator::findUniforms(fullPath);

                for (const auto& expectedUniform : shader.expectedUniforms) {
                    auto it = std::find(foundUniforms.begin(), foundUniforms.end(), expectedUniform);
                    if (it == foundUniforms.end()) {
                        std::cout << "  ❌ Missing uniform: " << expectedUniform << std::endl;
                        uniformIssues++;
                    } else {
                        std::cout << "  ✅ Found uniform: " << expectedUniform << std::endl;
                    }
                }

                std::cout << "  Total uniforms found: " << foundUniforms.size() << std::endl;
            }
        }

        if (checkedShaders == 0) {
            std::cout << "⚠️  No shaders with expected uniforms found to check" << std::endl;
            return TestResult::WARNING;
        }

        if (uniformIssues == 0) {
            std::cout << "✅ All expected uniforms found in " << checkedShaders << " shaders" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ " << uniformIssues << " uniform issues found" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check for expected uniform variables");

    // Test 4: Generate missing shader templates
    REGISTER_TEST(suite, "Generate Shader Templates", "shader",
                 "Generate basic templates for missing critical shaders") {
        std::vector<std::string> templatesToGenerate;

        for (const auto& shader : criticalShaders) {
            if (shader.required) {
                std::string fullPath = shaderBasePath + shader.path;
                if (!Utils::fileExists(fullPath)) {
                    templatesToGenerate.push_back(shader.path);
                }
            }
        }

        if (templatesToGenerate.empty()) {
            std::cout << "✅ No missing critical shaders - no templates needed" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "💡 SHADER TEMPLATE GENERATION RECOMMENDATIONS:" << std::endl;
            std::cout << "To fix the segfault, create these missing shader files:" << std::endl << std::endl;

            for (const auto& shaderPath : templatesToGenerate) {
                std::cout << "File: " << shaderBasePath << shaderPath << std::endl;

                if (shaderPath.find(".vert") != std::string::npos) {
                    std::cout << "Template content (Vertex Shader):" << std::endl;
                    std::cout << "#version 330 core" << std::endl;
                    std::cout << "layout (location = 0) in vec3 aPos;" << std::endl;
                    std::cout << "uniform mat4 u_viewProjection;" << std::endl;
                    std::cout << "void main() {" << std::endl;
                    std::cout << "    gl_Position = u_viewProjection * vec4(aPos, 1.0);" << std::endl;
                    std::cout << "}" << std::endl;
                } else if (shaderPath.find(".frag") != std::string::npos) {
                    std::cout << "Template content (Fragment Shader):" << std::endl;
                    std::cout << "#version 330 core" << std::endl;
                    std::cout << "out vec4 FragColor;" << std::endl;
                    std::cout << "void main() {" << std::endl;
                    std::cout << "    FragColor = vec4(1.0, 0.0, 1.0, 1.0); // Magenta placeholder" << std::endl;
                    std::cout << "}" << std::endl;
                }
                std::cout << std::endl;
            }

            std::cout << "⚠️  Create these files to prevent shader loading segfaults" << std::endl;
            return TestResult::FAIL;
        }
    }, "Provide templates for missing shaders");

    // Run all tests
    suite.runAllTests();

    return 0;
}