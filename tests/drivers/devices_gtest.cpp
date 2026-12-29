/**
 * devices_gtest.cpp - Google Test suite for AmigaOS Devices
 */

#include "lxa_test.h"

using namespace lxa::testing;

#define RAWKEY_A      0x20
#define RAWKEY_LSHIFT 0x60
#define RESET_WARNING 0x78
#define QUAL_LSHIFT   0x0001

class DeviceTest : public LxaTest {
protected:
    bool WaitForOutputContains(const char* marker, int timeout_ms = 5000) {
        int elapsed = 0;

        while (elapsed < timeout_ms) {
            RunCyclesWithVBlank(1);
            if (GetOutput().find(marker) != std::string::npos) {
                return true;
            }
            elapsed += 16;
        }

        return false;
    }

    void RunKeyboardDeviceTest(int timeout_ms = 10000) {
        int result = lxa_load_program("SYS:Tests/Devices/Keyboard", "");
        ASSERT_EQ(result, 0) << "Failed to load keyboard device test";

        ASSERT_TRUE(WaitForWindows(1, 5000));
        ASSERT_TRUE(WaitForOutputContains("Waiting for SHIFT key...", 5000));

        ASSERT_TRUE(lxa_inject_key(RAWKEY_LSHIFT, QUAL_LSHIFT, true));
        RunCyclesWithVBlank(10);

        ASSERT_TRUE(WaitForOutputContains("Waiting for keypad 1 and A...", 5000));

        ASSERT_TRUE(lxa_inject_key(0x1d, QUAL_LSHIFT, true));
        RunCyclesWithVBlank(10);

        ASSERT_TRUE(lxa_inject_key(RAWKEY_A, QUAL_LSHIFT, true));
        RunCyclesWithVBlank(10);

        ASSERT_TRUE(WaitForOutputContains("Waiting for reset-warning rawkey...", 5000));

        ASSERT_TRUE(lxa_inject_key(RESET_WARNING, QUAL_LSHIFT, true));
        RunCyclesWithVBlank(20);

        result = lxa_run_until_exit(timeout_ms);

        std::string output = GetOutput();
        if (result != 0 || output.find("FAIL:") != std::string::npos) {
            SCOPED_TRACE("Test Output:\n" + output);
        }

        EXPECT_EQ(result, 0) << "Test Keyboard exited with non-zero code";
        EXPECT_NE(output.find("PASS: keyboard.device tests passed"), std::string::npos)
            << "Keyboard device test did not report success";
    }

    void RunDeviceTest(const char* name, int timeout_ms = 5000) {
        std::string path = "SYS:Tests/Devices/" + std::string(name);
        int result = RunProgram(path.c_str(), "", timeout_ms);
        
        std::string output = GetOutput();
        
        if (result != 0 || output.find("FAIL:") != std::string::npos) {
            SCOPED_TRACE("Test Output:\n" + output);
        }

        EXPECT_EQ(result, 0) << "Test " << name << " exited with non-zero code";
        
        bool passed = (output.find("PASS") != std::string::npos) || 
                      (output.find("SUCCESS") != std::string::npos) ||
                      (output.find("All tests passed!") != std::string::npos) ||
                      (output.find("All Tests Completed") != std::string::npos) ||
                      (output.find("Done.") != std::string::npos);
        
        EXPECT_TRUE(passed) << "Test " << name << " did not report success";
    }

    /* writing the two 880 KB disk images takes about 10 emulated seconds:
     * file writes cost their AmigaOS 3.1 time (Phase 237d, dos/iotime) */
    void RunTrackdiskTest(int timeout_ms = 30000) {
        char df0_dir[] = "/tmp/lxa_test_DF0_XXXXXX";
        char df1_dir[] = "/tmp/lxa_test_DF1_XXXXXX";
        ASSERT_NE(mkdtemp(df0_dir), nullptr);
        ASSERT_NE(mkdtemp(df1_dir), nullptr);
        ASSERT_TRUE(lxa_add_drive("DF0", df0_dir));
        ASSERT_TRUE(lxa_add_drive("DF1", df1_dir));

        RunDeviceTest("Trackdisk", timeout_ms);

        std::string cleanup0 = std::string("rm -rf ") + df0_dir;
        std::string cleanup1 = std::string("rm -rf ") + df1_dir;
        system(cleanup0.c_str());
        system(cleanup1.c_str());
    }
};

TEST_F(DeviceTest, Clipboard) { RunDeviceTest("Clipboard"); }
TEST_F(DeviceTest, ConsoleAsync) { RunDeviceTest("ConsoleAsync"); }
TEST_F(DeviceTest, Gameport) { RunDeviceTest("Gameport"); }
TEST_F(DeviceTest, Input) { RunDeviceTest("Input"); }
TEST_F(DeviceTest, Keyboard) { RunKeyboardDeviceTest(); }
TEST_F(DeviceTest, Narrator) { RunDeviceTest("Narrator"); }
TEST_F(DeviceTest, OldSpeech) { RunDeviceTest("OldSpeech", 30000); }
TEST_F(DeviceTest, Parallel) { RunDeviceTest("Parallel"); }
TEST_F(DeviceTest, ParallelLoopback) { RunDeviceTest("ParallelLoopback"); }
TEST_F(DeviceTest, Printer) { RunDeviceTest("Printer"); }
TEST_F(DeviceTest, PrinterPeer) { RunDeviceTest("PrinterPeer"); }
TEST_F(DeviceTest, Ramdrive) { RunDeviceTest("Ramdrive"); }
TEST_F(DeviceTest, Scsi) { RunDeviceTest("Scsi"); }
TEST_F(DeviceTest, Serial) { RunDeviceTest("Serial"); }
TEST_F(DeviceTest, Timer) { RunDeviceTest("Timer"); }
TEST_F(DeviceTest, TimerAsync) { RunDeviceTest("TimerAsync"); }
TEST_F(DeviceTest, Trackdisk) { RunTrackdiskTest(); }
TEST_F(DeviceTest, Audio) { RunDeviceTest("Audio"); }

/*
 * The host's mixer: records tests/devices/tone and checks every tone.  The
 * same program recorded on an emulated A4000 with AmigaOS 3.1 has the same
 * pitches, sides and lengths.
 */
class ToneTest : public LxaTest {
protected:
    static constexpr int kRate = 44100;
    std::string wav_ = "lxa-tone-" + std::to_string(getpid()) + ".wav";
    std::vector<int16_t> pcm_;

    void SetUp() override {
        setenv("LXA_AUDIO_WAV", wav_.c_str(), 1);
        LxaTest::SetUp();
    }
    void TearDown() override {
        LxaTest::TearDown();
        unsetenv("LXA_AUDIO_WAV");
        remove(wav_.c_str());
    }

    /* the first loud sample from `at` on, and the end of that sound */
    bool Next(size_t &at, size_t &end) const {
        size_t n = pcm_.size() / 2, last;

        while (at < n && !Loud(at))
            at++;
        if (at >= n)
            return false;
        for (last = end = at; end < n && end - last < kRate / 50; end++)
            if (Loud(end))
                last = end;
        end = last + 1;
        return true;
    }
    bool Loud(size_t i) const { return abs(pcm_[i * 2]) > 300 || abs(pcm_[i * 2 + 1]) > 300; }

    /* pitch (rising edges a second) and loudness of a part of one side */
    void Check(const char *what, size_t from, double secs, int side, double hz, int peak) const {
        size_t n = (size_t)(secs * kRate);
        int edges = 0, top = 0, other = 0;

        ASSERT_LE((from + n) * 2, pcm_.size()) << what;
        for (size_t i = from + 1; i < from + n; i++) {
            int a = pcm_[(i - 1) * 2 + side], b = pcm_[i * 2 + side];

            edges += a < 0 && b >= 0;
            top = std::max(top, abs(b));
            other = std::max(other, abs(pcm_[i * 2 + 1 - side]));
        }
        EXPECT_NEAR(edges / secs, hz, 1.5 / secs) << what;
        EXPECT_EQ(top, peak) << what;
        EXPECT_EQ(other, 0) << what;
    }
};

TEST_F(ToneTest, PitchLoudnessSideAndLength) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Devices/Tone", ""), 0);
    ASSERT_EQ(lxa_run_until_exit(20000), 0);
    RunCyclesWithVBlank(5);

    FILE *f = fopen(wav_.c_str(), "rb");
    ASSERT_NE(f, nullptr);
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    ASSERT_GT(size, 44);
    fseek(f, 44, SEEK_SET);
    pcm_.resize((size_t)(size - 44) / 2);
    ASSERT_EQ(fread(pcm_.data(), 2, pcm_.size(), f), pcm_.size());
    fclose(f);

    size_t at = 0, end = 0;
    ASSERT_TRUE(Next(at, end));
    EXPECT_NEAR((end - at) / (double)kRate, 0.499, 0.002);
    Check("one sound", at, 0.45, 0, 494.8, 12800);

    at = end;
    ASSERT_TRUE(Next(at, end));
    EXPECT_NEAR((end - at) / (double)kRate, 0.501, 0.002) << "a gap between two queued sounds";
    Check("queued, first", at, 0.24, 0, 247.4, 12800);
    Check("queued, second", at + kRate * 26 / 100, 0.23, 0, 494.8, 12800);

    at = end;
    ASSERT_TRUE(Next(at, end));
    EXPECT_NEAR((end - at) / (double)kRate, 1.0, 0.06);
    Check("endless", at, 0.4, 0, 247.4, 12800);
    Check("after ADCMD_PERVOL", end - kRate * 4 / 10, 0.39, 0, 494.8, 6400);

    at = end;
    ASSERT_TRUE(Next(at, end));
    EXPECT_NEAR((end - at) / (double)kRate, 0.5, 0.06);
    Check("registers", at, 0.4, 1, 329.9, 12800);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
