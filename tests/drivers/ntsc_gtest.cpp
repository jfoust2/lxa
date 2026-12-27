/**
 * ntsc_gtest.cpp - the NTSC machine (lxa --ntsc, LXA_NTSC=1)
 *
 * Runs the probe intuition/wbvideo on lxa's NTSC machine and compares its
 * output with tests/probes/intuition/wbvideo.ntsc.ref.out, captured on
 * AmigaOS 3.1 on an NTSC A4000: 60 Hz, a 640x200 Workbench, ntsc.monitor
 * as the default monitor, PAL modes without a monitor, the 715909 Hz E
 * clock.  The PAL output of the same probe is wbvideo.ref.out
 * (ref_expected_outputs).
 *
 * And the classic machine (lxa --classic, LXA_CLASSIC=1): the bitmap layouts
 * of an AmigaOS 3.1 without screenmode prefs, probe graphics/bmattr.
 *
 * And lxa --fast-disk (LXA_FAST_DISK=1), with the probe dos/iotime.
 */

#include "lxa_test.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace lxa::testing;

class NtscTest : public LxaTest {
protected:
    NtscTest() { setenv("LXA_NTSC", "1", 1); }
    ~NtscTest() override { setenv("LXA_NTSC", "0", 1); }
};

static std::string StripCR(const std::string &s) {
    std::string r;
    for (char c : s)
        if (c != '\r')
            r += c;
    return r;
}

TEST_F(NtscTest, MachineFactsMatchNtscReference) {
    std::ifstream f(LXA_PROBE_REF_DIR "/intuition/wbvideo.ntsc.ref.out", std::ios::binary);
    ASSERT_TRUE(f.good()) << "missing wbvideo.ntsc.ref.out";
    std::stringstream want;
    want << f.rdbuf();

    ASSERT_EQ(lxa_load_program("SYS:Tests/Probes/intuition/wbvideo", ""), 0);
    EXPECT_EQ(lxa_run_until_exit(60000), 0);
    EXPECT_EQ(StripCR(GetOutput()), StripCR(want.str()));
}

TEST_F(NtscTest, WorkbenchScreenIs640x200) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Probes/intuition/wbvideo", ""), 0);
    RunFrames(20);
    int w = 0, h = 0, d = 0;
    ASSERT_TRUE(lxa_get_screen_dimensions(&w, &h, &d));
    EXPECT_EQ(w, 640);
    EXPECT_EQ(h, 200);
    lxa_run_until_exit(60000);
}

class ClassicLayoutTest : public LxaTest {
protected:
    ClassicLayoutTest() { setenv("LXA_CLASSIC", "1", 1); }
    ~ClassicLayoutTest() override { setenv("LXA_CLASSIC", "0", 1); }
};

/* the Workbench has plain planes of 80 bytes a row (Fish 421 EZAsm window) */
TEST_F(ClassicLayoutTest, BitMapsMatchReferenceWithoutPrefs) {
    std::ifstream f(LXA_PROBE_REF_DIR "/graphics/bmattr.classic.ref.out", std::ios::binary);
    ASSERT_TRUE(f.good()) << "missing bmattr.classic.ref.out";
    std::stringstream want;
    want << f.rdbuf();

    ASSERT_EQ(lxa_load_program("SYS:Tests/Probes/graphics/bmattr", ""), 0);
    EXPECT_EQ(lxa_run_until_exit(60000), 0);
    EXPECT_EQ(StripCR(GetOutput()), StripCR(want.str()));
}

class FastDiskTest : public LxaTest {
protected:
    FastDiskTest() { setenv("LXA_FAST_DISK", "1", 1); }
    ~FastDiskTest() override { setenv("LXA_FAST_DISK", "0", 1); }
};

/* microseconds of a line "name: 2^n us (us)", -1 if it is missing */
static long IoMicros(const std::string &out, const std::string &name) {
    size_t p = out.find(name + ": 2^");
    if (p != std::string::npos)
        p = out.find('(', p);
    return p == std::string::npos ? -1 : std::atol(out.c_str() + p + 1);
}

/* AmigaOS 3.1 takes 1088 us for a Read() on RAM: and 5975 us for Open() and
 * Close() (dos/iotime.ref.out has the powers of two); --fast-disk leaves
 * mostly the CPU time, but never no time at all (Fish DiskPerf divides by it) */
TEST_F(FastDiskTest, FileOperationsAreCheap) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Probes/dos/iotime", "v"), 0);
    EXPECT_EQ(lxa_run_until_exit(60000), 0);
    const std::string out = GetOutput();
    EXPECT_GT(IoMicros(out, "read 1"), 0) << out;
    EXPECT_LT(IoMicros(out, "read 1"), 300) << out;
    EXPECT_GT(IoMicros(out, "open + close"), 0) << out;
    EXPECT_LT(IoMicros(out, "open + close"), 1500) << out;
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
