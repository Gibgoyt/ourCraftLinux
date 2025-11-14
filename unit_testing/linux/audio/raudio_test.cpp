#include "../common/test_framework.h"
#include <fstream>
#include <dlfcn.h>

using namespace LinuxTestFramework;

// Function pointer types for raudio (if we can load it dynamically)
typedef void (*InitAudioDeviceFunc)(void);
typedef void (*CloseAudioDeviceFunc)(void);
typedef bool (*IsAudioDeviceReadyFunc)(void);

class RAudioTester {
private:
    void* rAudioHandle = nullptr;

public:
    bool findRAudioSources() {
        std::vector<std::string> searchPaths = {
            "thirdparty/raudio/src/raudio.c",
            "../thirdparty/raudio/src/raudio.c",
            "../../thirdparty/raudio/src/raudio.c",
            "./raudio/src/raudio.c"
        };

        for (const auto& path : searchPaths) {
            if (Utils::fileExists(path)) {
                std::cout << "✅ Found raudio source: " << path << std::endl;
                return analyzeRAudioSource(path);
            }
        }

        std::cout << "❌ raudio source files not found" << std::endl;
        return false;
    }

    bool analyzeRAudioSource(const std::string& sourcePath) {
        std::ifstream file(sourcePath);
        if (!file.is_open()) {
            return false;
        }

        std::cout << "Analyzing raudio source code..." << std::endl;

        std::string line;
        std::vector<std::string> functions;
        std::vector<std::string> includes;
        bool hasALSASupport = false;
        bool hasPulseSupport = false;
        bool hasLinuxBackend = false;

        while (std::getline(file, line)) {
            // Look for function definitions
            if (line.find("RLAPI") != std::string::npos && line.find("(") != std::string::npos) {
                functions.push_back(line);
            }

            // Look for includes
            if (line.find("#include") != std::string::npos) {
                includes.push_back(line);

                if (line.find("alsa/asoundlib.h") != std::string::npos) {
                    hasALSASupport = true;
                }
                if (line.find("pulse/") != std::string::npos) {
                    hasPulseSupport = true;
                }
            }

            // Look for Linux backend
            if (line.find("PLATFORM_LINUX") != std::string::npos ||
                line.find("__linux__") != std::string::npos) {
                hasLinuxBackend = true;
            }
        }

        std::cout << "raudio Analysis Results:" << std::endl;
        std::cout << "  Functions found: " << functions.size() << std::endl;
        std::cout << "  ALSA support: " << (hasALSASupport ? "✅" : "❌") << std::endl;
        std::cout << "  PulseAudio support: " << (hasPulseSupport ? "✅" : "❌") << std::endl;
        std::cout << "  Linux backend: " << (hasLinuxBackend ? "✅" : "❌") << std::endl;

        // Show key functions
        std::cout << "Key raudio functions:" << std::endl;
        int funcCount = 0;
        for (const auto& func : functions) {
            if (funcCount < 5) { // Show first 5 functions
                std::cout << "  " << func << std::endl;
                funcCount++;
            }
        }
        if (functions.size() > 5) {
            std::cout << "  ... and " << (functions.size() - 5) << " more functions" << std::endl;
        }

        return hasLinuxBackend;
    }

    bool checkOurCraftAudioIntegration() {
        std::vector<std::string> audioFiles = {
            "src/gameLayer/audioEngineRaudioBackend.cpp",
            "../src/gameLayer/audioEngineRaudioBackend.cpp",
            "../../src/gameLayer/audioEngineRaudioBackend.cpp"
        };

        for (const auto& audioFile : audioFiles) {
            if (Utils::fileExists(audioFile)) {
                std::cout << "✅ Found OurCraft audio engine: " << audioFile << std::endl;
                return analyzeOurCraftAudioEngine(audioFile);
            }
        }

        std::cout << "❌ OurCraft audio engine not found" << std::endl;
        return false;
    }

    bool analyzeOurCraftAudioEngine(const std::string& audioFilePath) {
        std::ifstream file(audioFilePath);
        if (!file.is_open()) {
            return false;
        }

        std::cout << "Analyzing OurCraft audio engine..." << std::endl;

        std::string line;
        bool hasRAudioInclude = false;
        bool hasInitFunction = false;
        bool hasPlayFunction = false;
        std::vector<std::string> audioFunctions;

        while (std::getline(file, line)) {
            // Look for raudio includes
            if (line.find("#include") != std::string::npos && line.find("raudio") != std::string::npos) {
                hasRAudioInclude = true;
                std::cout << "  Found raudio include: " << line << std::endl;
            }

            // Look for audio functions
            if (line.find("InitAudioDevice") != std::string::npos) {
                hasInitFunction = true;
                audioFunctions.push_back("InitAudioDevice");
            }
            if (line.find("PlaySound") != std::string::npos || line.find("playSound") != std::string::npos) {
                hasPlayFunction = true;
                audioFunctions.push_back("PlaySound");
            }
        }

        std::cout << "OurCraft Audio Engine Analysis:" << std::endl;
        std::cout << "  raudio include: " << (hasRAudioInclude ? "✅" : "❌") << std::endl;
        std::cout << "  Init function: " << (hasInitFunction ? "✅" : "❌") << std::endl;
        std::cout << "  Play function: " << (hasPlayFunction ? "✅" : "❌") << std::endl;

        if (!audioFunctions.empty()) {
            std::cout << "  Audio functions found:" << std::endl;
            for (const auto& func : audioFunctions) {
                std::cout << "    - " << func << std::endl;
            }
        }

        return hasRAudioInclude && (hasInitFunction || hasPlayFunction);
    }

    bool checkAudioResources() {
        std::vector<std::string> audioPaths = {
            "resources/sounds/",
            "../resources/sounds/",
            "resources/music/",
            "../resources/music/"
        };

        bool foundSounds = false;
        bool foundMusic = false;

        for (const auto& path : audioPaths) {
            if (Utils::directoryExists(path)) {
                auto files = Utils::listDirectory(path);
                if (!files.empty()) {
                    std::cout << "Found audio directory: " << path << " (" << files.size() << " files)" << std::endl;

                    // Count audio file types
                    int wavCount = 0, oggCount = 0, mp3Count = 0;
                    for (const auto& file : files) {
                        if (Utils::endsWith(file, ".wav")) wavCount++;
                        else if (Utils::endsWith(file, ".ogg")) oggCount++;
                        else if (Utils::endsWith(file, ".mp3")) mp3Count++;
                    }

                    std::cout << "  WAV files: " << wavCount << std::endl;
                    std::cout << "  OGG files: " << oggCount << std::endl;
                    std::cout << "  MP3 files: " << mp3Count << std::endl;

                    if (path.find("sounds") != std::string::npos) foundSounds = true;
                    if (path.find("music") != std::string::npos) foundMusic = true;
                }
            }
        }

        std::cout << "Audio resources summary:" << std::endl;
        std::cout << "  Sound effects: " << (foundSounds ? "✅" : "❌") << std::endl;
        std::cout << "  Background music: " << (foundMusic ? "✅" : "❌") << std::endl;

        return foundSounds || foundMusic;
    }

    bool testRAudioCompilation() {
        // Check if we can find a compiled raudio library or object file
        std::vector<std::string> compiledPaths = {
            "build/thirdparty/raudio/CMakeFiles/raudio.dir/src/raudio.c.o",
            "build/CMakeFiles/raudio.dir/",
            "thirdparty/raudio/build/",
            "libraylib.a"  // Sometimes raudio is compiled into raylib
        };

        for (const auto& path : compiledPaths) {
            if (Utils::fileExists(path) || Utils::directoryExists(path)) {
                std::cout << "✅ Found compiled raudio artifact: " << path << std::endl;
                return true;
            }
        }

        std::cout << "⚠️  No compiled raudio artifacts found" << std::endl;
        return false;
    }

    ~RAudioTester() {
        if (rAudioHandle) {
            dlclose(rAudioHandle);
        }
    }
};

int main() {
    TestSuite suite("raudio Backend Audio System", true);

    RAudioTester raudioTester;

    // Test 1: raudio source availability
    REGISTER_TEST(suite, "raudio Source Files", "source",
                 "Check if raudio source files are available") {
        if (raudioTester.findRAudioSources()) {
            TEST_PASS();
        } else {
            std::cout << "❌ raudio source files not found" << std::endl;
            std::cout << "This may cause audio system compilation failures" << std::endl;
            return TestResult::FAIL;
        }
    }, "Locate raudio source code");

    // Test 2: OurCraft audio integration
    REGISTER_TEST(suite, "OurCraft Audio Integration", "integration",
                 "Check OurCraft's audio engine integration") {
        if (raudioTester.checkOurCraftAudioIntegration()) {
            std::cout << "✅ OurCraft audio engine properly integrated with raudio" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ OurCraft audio engine integration issues detected" << std::endl;
            return TestResult::FAIL;
        }
    }, "Verify OurCraft audio engine");

    // Test 3: Audio resource files
    REGISTER_TEST(suite, "Audio Resource Files", "resources",
                 "Check availability of audio resource files") {
        if (raudioTester.checkAudioResources()) {
            std::cout << "✅ Audio resource files found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  Limited or no audio resource files found" << std::endl;
            return TestResult::WARNING;
        }
    }, "Check audio resource availability");

    // Test 4: raudio compilation artifacts
    REGISTER_TEST(suite, "raudio Compilation", "compilation",
                 "Check if raudio has been compiled successfully") {
        if (raudioTester.testRAudioCompilation()) {
            std::cout << "✅ raudio compilation artifacts found" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  No raudio compilation artifacts found" << std::endl;
            std::cout << "raudio may need to be compiled with OurCraft" << std::endl;
            return TestResult::WARNING;
        }
    }, "Check raudio compilation status");

    // Test 5: Audio backend dependencies
    REGISTER_TEST(suite, "Audio Backend Dependencies", "dependencies",
                 "Check dependencies required by raudio on Linux") {
        bool hasALSA = Utils::checkLibraryAvailable("libasound.so");
        bool hasPulse = Utils::checkLibraryAvailable("libpulse.so");

        std::cout << "Audio backend dependencies:" << std::endl;
        std::cout << "  ALSA: " << (hasALSA ? "✅" : "❌") << std::endl;
        std::cout << "  PulseAudio: " << (hasPulse ? "✅" : "❌") << std::endl;

        if (hasALSA) {
            std::cout << "✅ Primary audio backend (ALSA) available" << std::endl;
            TEST_PASS();
        } else if (hasPulse) {
            std::cout << "⚠️  Only PulseAudio available - may work but ALSA preferred" << std::endl;
            return TestResult::WARNING;
        } else {
            std::cout << "❌ No compatible audio backends found" << std::endl;
            std::cout << "Install ALSA: sudo apt install libasound2-dev" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check required audio libraries");

    // Test 6: Audio format support
    REGISTER_TEST(suite, "Audio Format Support", "formats",
                 "Analyze supported audio formats in raudio") {
        // This would typically require examining the raudio source
        // For now, we'll check for common audio libraries
        std::vector<std::pair<std::string, std::string>> audioLibs = {
            {"libvorbisfile.so", "OGG Vorbis"},
            {"libFLAC.so", "FLAC"},
            {"libmpg123.so", "MP3"},
            {"libsndfile.so", "Various formats"}
        };

        std::vector<std::string> supportedFormats;
        for (const auto& lib : audioLibs) {
            if (Utils::checkLibraryAvailable(lib.first)) {
                supportedFormats.push_back(lib.second);
                std::cout << "✅ " << lib.second << " support available" << std::endl;
            } else {
                std::cout << "⚠️  " << lib.second << " support not available" << std::endl;
            }
        }

        if (!supportedFormats.empty()) {
            std::cout << "Supported formats: " << supportedFormats.size() << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  Limited audio format support detected" << std::endl;
            return TestResult::WARNING;
        }
    }, "Check audio codec support");

    // Test 7: Generate raudio recommendations
    REGISTER_TEST(suite, "raudio Recommendations", "recommendations",
                 "Provide recommendations for raudio setup") {
        std::cout << std::endl << "💡 RAUDIO SETUP RECOMMENDATIONS:" << std::endl;
        std::cout << "===============================" << std::endl;

        bool hasALSA = Utils::checkLibraryAvailable("libasound.so");
        bool hasRAudioSrc = raudioTester.findRAudioSources();
        bool hasIntegration = raudioTester.checkOurCraftAudioIntegration();

        if (!hasALSA) {
            std::cout << "🔴 CRITICAL: Install ALSA development headers:" << std::endl;
            std::cout << "   sudo apt install libasound2-dev" << std::endl << std::endl;
        }

        if (!hasRAudioSrc) {
            std::cout << "🔴 CRITICAL: raudio source files missing!" << std::endl;
            std::cout << "   Ensure third-party dependencies are properly included" << std::endl << std::endl;
        }

        if (!hasIntegration) {
            std::cout << "🔴 CRITICAL: OurCraft audio engine integration broken!" << std::endl;
            std::cout << "   Check audioEngineRaudioBackend.cpp file" << std::endl << std::endl;
        }

        std::cout << "🔧 OPTIMIZATION SUGGESTIONS:" << std::endl;
        std::cout << "1. Install additional audio codecs for broader format support:" << std::endl;
        std::cout << "   sudo apt install libvorbis-dev libflac-dev libmpg123-dev" << std::endl;
        std::cout << "2. Consider PulseAudio for better desktop integration:" << std::endl;
        std::cout << "   sudo apt install libpulse-dev" << std::endl;
        std::cout << "3. Verify audio resources are properly installed" << std::endl;

        if (hasALSA && hasRAudioSrc && hasIntegration) {
            std::cout << "✅ raudio backend should work correctly" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ raudio backend requires fixes before OurCraft can use audio" << std::endl;
            return TestResult::FAIL;
        }
    }, "Provide setup recommendations");

    // Run all tests
    suite.runAllTests();

    return 0;
}