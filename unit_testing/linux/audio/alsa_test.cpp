#include "../common/test_framework.h"
#include <alsa/asoundlib.h>
#include <fstream>
#include <map>

using namespace LinuxTestFramework;

class ALSATester {
public:
    bool checkALSALibrary() {
        return Utils::checkLibraryAvailable("libasound.so");
    }

    std::string getALSAVersion() {
        return std::string(snd_asoundlib_version());
    }

    std::vector<std::string> listPlaybackDevices() {
        std::vector<std::string> devices;

        void **hints;
        if (snd_device_name_hint(-1, "pcm", &hints) < 0) {
            return devices;
        }

        for (void **hint = hints; *hint != nullptr; ++hint) {
            char *name = snd_device_name_get_hint(*hint, "NAME");
            char *desc = snd_device_name_get_hint(*hint, "DESC");
            char *ioid = snd_device_name_get_hint(*hint, "IOID");

            if (name && (!ioid || strcmp(ioid, "Output") == 0)) {
                std::string deviceInfo = std::string(name);
                if (desc) {
                    deviceInfo += " (" + std::string(desc) + ")";
                }
                devices.push_back(deviceInfo);
            }

            if (name) free(name);
            if (desc) free(desc);
            if (ioid) free(ioid);
        }

        snd_device_name_free_hint(hints);
        return devices;
    }

    bool testDeviceOpen(const std::string& deviceName) {
        snd_pcm_t *handle;
        int err;

        err = snd_pcm_open(&handle, deviceName.c_str(), SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK);

        if (err < 0) {
            std::cout << "❌ Cannot open device " << deviceName << ": " << snd_strerror(err) << std::endl;
            return false;
        }

        std::cout << "✅ Successfully opened device: " << deviceName << std::endl;

        // Get hardware parameters
        snd_pcm_hw_params_t *params;
        snd_pcm_hw_params_alloca(&params);

        err = snd_pcm_hw_params_any(handle, params);
        if (err < 0) {
            std::cout << "⚠️  Cannot get hardware parameters: " << snd_strerror(err) << std::endl;
        } else {
            // Get supported sample rates
            unsigned int min_rate, max_rate;
            int dir = 0;

            if (snd_pcm_hw_params_get_rate_min(params, &min_rate, &dir) >= 0 &&
                snd_pcm_hw_params_get_rate_max(params, &max_rate, &dir) >= 0) {
                std::cout << "  Sample rate range: " << min_rate << " - " << max_rate << " Hz" << std::endl;
            }

            // Check common sample rates
            unsigned int rates[] = {44100, 48000, 96000};
            for (unsigned int rate : rates) {
                unsigned int test_rate = rate;
                dir = 0;
                if (snd_pcm_hw_params_test_rate(handle, params, test_rate, dir) == 0) {
                    std::cout << "  ✅ Supports " << rate << " Hz" << std::endl;
                }
            }

            // Get supported formats
            snd_pcm_format_t formats[] = {
                SND_PCM_FORMAT_S16_LE,
                SND_PCM_FORMAT_S24_LE,
                SND_PCM_FORMAT_S32_LE,
                SND_PCM_FORMAT_FLOAT_LE
            };

            for (auto format : formats) {
                if (snd_pcm_hw_params_test_format(handle, params, format) == 0) {
                    std::cout << "  ✅ Supports format: " << snd_pcm_format_name(format) << std::endl;
                }
            }
        }

        snd_pcm_close(handle);
        return true;
    }

    bool testSoundGeneration(const std::string& deviceName) {
        snd_pcm_t *handle;
        int err;

        // Open device
        err = snd_pcm_open(&handle, deviceName.c_str(), SND_PCM_STREAM_PLAYBACK, 0);
        if (err < 0) {
            std::cout << "❌ Cannot open device for sound test: " << snd_strerror(err) << std::endl;
            return false;
        }

        // Set hardware parameters
        snd_pcm_hw_params_t *params;
        snd_pcm_hw_params_alloca(&params);
        snd_pcm_hw_params_any(handle, params);

        // Set basic parameters
        snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_S16_LE);
        snd_pcm_hw_params_set_channels(handle, params, 2);
        unsigned int rate = 44100;
        snd_pcm_hw_params_set_rate_near(handle, params, &rate, 0);

        err = snd_pcm_hw_params(handle, params);
        if (err < 0) {
            std::cout << "⚠️  Cannot set hardware parameters: " << snd_strerror(err) << std::endl;
            snd_pcm_close(handle);
            return false;
        }

        // Prepare device
        err = snd_pcm_prepare(handle);
        if (err < 0) {
            std::cout << "⚠️  Cannot prepare device: " << snd_strerror(err) << std::endl;
            snd_pcm_close(handle);
            return false;
        }

        std::cout << "✅ Audio device prepared successfully for playback" << std::endl;

        // Note: We won't actually play sound in this test to avoid noise
        // But we've verified that the device can be configured for playback

        snd_pcm_close(handle);
        return true;
    }

    std::map<std::string, std::string> getSystemAudioInfo() {
        std::map<std::string, std::string> info;

        // Check ALSA configuration files
        std::vector<std::string> configPaths = {
            "/etc/asound.conf",
            "~/.asoundrc",
            "/proc/asound/version",
            "/proc/asound/cards"
        };

        for (const auto& path : configPaths) {
            if (Utils::fileExists(path)) {
                info[path] = "exists";
            }
        }

        // Get ALSA version from proc
        std::ifstream versionFile("/proc/asound/version");
        if (versionFile.is_open()) {
            std::string version;
            std::getline(versionFile, version);
            info["kernel_version"] = version;
        }

        // Get sound cards
        std::ifstream cardsFile("/proc/asound/cards");
        if (cardsFile.is_open()) {
            std::string line;
            std::string cards;
            while (std::getline(cardsFile, line)) {
                cards += line + "\n";
            }
            info["sound_cards"] = cards;
        }

        return info;
    }
};

int main() {
    TestSuite suite("ALSA Audio System", true);

    ALSATester alsaTester;

    // Test 1: ALSA library availability
    REGISTER_TEST(suite, "ALSA Library Availability", "library",
                 "Check if ALSA library is properly installed") {
        if (alsaTester.checkALSALibrary()) {
            std::cout << "✅ ALSA library found" << std::endl;
            std::cout << "Version: " << alsaTester.getALSAVersion() << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ ALSA library not found" << std::endl;
            std::cout << "Install with: sudo apt install libasound2-dev" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check ALSA library installation");

    // Test 2: ALSA kernel modules
    REGISTER_TEST(suite, "ALSA Kernel Support", "kernel",
                 "Check if ALSA kernel modules are loaded") {
        if (Utils::directoryExists("/proc/asound")) {
            auto audioInfo = alsaTester.getSystemAudioInfo();

            std::cout << "✅ ALSA kernel support detected" << std::endl;

            if (audioInfo.count("kernel_version")) {
                std::cout << "Kernel ALSA version: " << audioInfo["kernel_version"] << std::endl;
            }

            if (audioInfo.count("sound_cards") && !audioInfo["sound_cards"].empty()) {
                std::cout << "Sound cards detected:" << std::endl;
                std::cout << audioInfo["sound_cards"] << std::endl;
                TEST_PASS();
            } else {
                std::cout << "⚠️  ALSA kernel support present but no sound cards detected" << std::endl;
                return TestResult::WARNING;
            }
        } else {
            std::cout << "❌ ALSA kernel support not found (/proc/asound missing)" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check ALSA kernel module status");

    // Test 3: Audio device enumeration
    REGISTER_TEST(suite, "Audio Device Enumeration", "devices",
                 "Enumerate available audio playback devices") {
        auto devices = alsaTester.listPlaybackDevices();

        if (!devices.empty()) {
            std::cout << "✅ Found " << devices.size() << " audio device(s):" << std::endl;
            for (size_t i = 0; i < devices.size(); ++i) {
                std::cout << "  " << i << ": " << devices[i] << std::endl;
            }
            TEST_PASS();
        } else {
            std::cout << "❌ No audio devices found" << std::endl;
            return TestResult::FAIL;
        }
    }, "List all available audio devices");

    // Test 4: Default device test
    REGISTER_TEST(suite, "Default Device Test", "default",
                 "Test opening and configuring the default audio device") {
        if (alsaTester.testDeviceOpen("default")) {
            TEST_PASS();
        } else {
            std::cout << "❌ Failed to open default audio device" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test default audio device functionality");

    // Test 5: PulseAudio device test
    REGISTER_TEST(suite, "PulseAudio Device Test", "pulse",
                 "Test PulseAudio device if available") {
        if (alsaTester.testDeviceOpen("pulse")) {
            std::cout << "✅ PulseAudio device accessible through ALSA" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "⚠️  PulseAudio device not accessible or not installed" << std::endl;
            return TestResult::WARNING;
        }
    }, "Test PulseAudio integration");

    // Test 6: Hardware device test
    REGISTER_TEST(suite, "Hardware Device Test", "hardware",
                 "Test direct hardware audio device access") {
        std::vector<std::string> hwDevices = {"hw:0,0", "hw:0", "plughw:0,0"};

        bool hwDeviceWorked = false;
        for (const auto& device : hwDevices) {
            if (alsaTester.testDeviceOpen(device)) {
                std::cout << "✅ Hardware device " << device << " is accessible" << std::endl;
                hwDeviceWorked = true;
                break;
            }
        }

        if (hwDeviceWorked) {
            TEST_PASS();
        } else {
            std::cout << "⚠️  No hardware devices accessible" << std::endl;
            return TestResult::WARNING;
        }
    }, "Test hardware audio device access");

    // Test 7: Audio configuration test
    REGISTER_TEST(suite, "Audio Configuration", "config",
                 "Test audio device configuration and setup") {
        if (alsaTester.testSoundGeneration("default")) {
            std::cout << "✅ Audio device can be configured for playback" << std::endl;
            TEST_PASS();
        } else {
            std::cout << "❌ Failed to configure audio device for playback" << std::endl;
            return TestResult::FAIL;
        }
    }, "Test audio device configuration");

    // Test 8: User permissions
    REGISTER_TEST(suite, "Audio Permissions", "permissions",
                 "Check user permissions for audio devices") {
        // Check if user is in audio group
        std::string groups = Utils::executeCommand("groups");
        bool inAudioGroup = groups.find("audio") != std::string::npos;

        std::cout << "User groups: " << groups << std::endl;

        if (inAudioGroup) {
            std::cout << "✅ User is in audio group" << std::endl;
        } else {
            std::cout << "⚠️  User is not in audio group" << std::endl;
        }

        // Check device permissions
        std::vector<std::string> devicePaths = {
            "/dev/snd/controlC0",
            "/dev/snd/pcmC0D0p"
        };

        bool hasDeviceAccess = false;
        for (const auto& device : devicePaths) {
            if (Utils::fileExists(device)) {
                std::cout << "Found audio device: " << device << std::endl;
                hasDeviceAccess = true;
            }
        }

        if (hasDeviceAccess) {
            std::cout << "✅ Audio devices accessible" << std::endl;
            TEST_PASS();
        } else if (inAudioGroup) {
            std::cout << "⚠️  In audio group but no devices found" << std::endl;
            return TestResult::WARNING;
        } else {
            std::cout << "❌ No audio device access - add user to audio group:" << std::endl;
            std::cout << "sudo usermod -a -G audio $USER" << std::endl;
            return TestResult::FAIL;
        }
    }, "Check user audio permissions");

    // Run all tests
    suite.runAllTests();

    return 0;
}