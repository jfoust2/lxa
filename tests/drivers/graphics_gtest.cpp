/**
 * graphics_gtest.cpp - Google Test suite for Graphics library functions
 */

#include "lxa_test.h"

#include <cstring>
#include <string>
#include <vector>

using namespace lxa::testing;

class GraphicsTest : public LxaTest {
protected:
    void SetUp() override {
        LxaTest::SetUp();
    }

    void RunGraphicsTest(const char* name, int timeout_ms = 5000) {
        std::string path = "SYS:Tests/Graphics/" + std::string(name);
        int result = RunProgram(path.c_str(), "", timeout_ms);
        
        std::string output = GetOutput();
        
        if (result != 0 || output.find("FAIL:") != std::string::npos) {
            SCOPED_TRACE("Test Output:\n" + output);
        }

        EXPECT_EQ(result, 0) << "Test " << name << " exited with non-zero code";
        
        bool passed = (output.find("PASS") != std::string::npos) || 
                      (output.find("SUCCESS") != std::string::npos) ||
                      (output.find("All tests passed!") != std::string::npos) ||
                      (output.find("Done.") != std::string::npos);
        
        EXPECT_TRUE(passed) << "Test " << name << " did not report success";
    }
};

TEST_F(GraphicsTest, AllocRaster) { RunGraphicsTest("AllocRaster"); }
TEST_F(GraphicsTest, AllocBitMap) { RunGraphicsTest("AllocBitMap"); }
TEST_F(GraphicsTest, AreaEllipse) { RunGraphicsTest("AreaEllipse"); }
TEST_F(GraphicsTest, AreaFill) { RunGraphicsTest("AreaFill"); }
TEST_F(GraphicsTest, BltBitMap) { RunGraphicsTest("BltBitMap"); }
TEST_F(GraphicsTest, BlitterQueue) { RunGraphicsTest("BlitterQueue"); }
TEST_F(GraphicsTest, BltBitMapRastPort) { RunGraphicsTest("BltBitMapRastPort"); }
TEST_F(GraphicsTest, BltMaskBitMapRastPort) { RunGraphicsTest("BltMaskBitMapRastPort"); }
TEST_F(GraphicsTest, BitMapUtils) { RunGraphicsTest("BitMapUtils"); }
TEST_F(GraphicsTest, BltPattern) { RunGraphicsTest("BltPattern"); }
TEST_F(GraphicsTest, ClipBlit) { RunGraphicsTest("ClipBlit"); }
TEST_F(GraphicsTest, ColorsPens) { RunGraphicsTest("ColorsPens"); }
TEST_F(GraphicsTest, Copper) { RunGraphicsTest("Copper"); }
TEST_F(GraphicsTest, DisplayViewPort) { RunGraphicsTest("DisplayViewPort"); }
TEST_F(GraphicsTest, DiskfontContents) { RunGraphicsTest("DiskfontContents"); }
TEST_F(GraphicsTest, DiskfontExt) { RunGraphicsTest("DiskfontExt"); }
TEST_F(GraphicsTest, DrawEllipse) { RunGraphicsTest("DrawEllipse"); }
TEST_F(GraphicsTest, Flood) { RunGraphicsTest("Flood"); }
TEST_F(GraphicsTest, HwBlitter) { RunGraphicsTest("HwBlitter"); }
TEST_F(GraphicsTest, InitBitMap) { RunGraphicsTest("InitBitMap"); }
TEST_F(GraphicsTest, InitRastPort) { RunGraphicsTest("InitRastPort"); }
TEST_F(GraphicsTest, LayerClipping) { RunGraphicsTest("LayerClipping"); }
TEST_F(GraphicsTest, LineDraw) { RunGraphicsTest("LineDraw"); }
TEST_F(GraphicsTest, MonitorList) { RunGraphicsTest("MonitorList"); }
TEST_F(GraphicsTest, PenState) { RunGraphicsTest("PenState"); }
TEST_F(GraphicsTest, PixelArray8) { RunGraphicsTest("PixelArray8"); }
TEST_F(GraphicsTest, PixelOps) { RunGraphicsTest("PixelOps"); }
TEST_F(GraphicsTest, PolyDraw) { RunGraphicsTest("PolyDraw"); }
TEST_F(GraphicsTest, RectFill) { RunGraphicsTest("RectFill"); }
TEST_F(GraphicsTest, Regions) { RunGraphicsTest("Regions"); }
TEST_F(GraphicsTest, RegionsExt) { RunGraphicsTest("RegionsExt"); }
TEST_F(GraphicsTest, SpritesGels) { RunGraphicsTest("SpritesGels"); }
TEST_F(GraphicsTest, RPAttrs) { RunGraphicsTest("RPAttrs"); }
TEST_F(GraphicsTest, SetRast) { RunGraphicsTest("SetRast"); }
TEST_F(GraphicsTest, TextExtent) { RunGraphicsTest("TextExtent"); }
TEST_F(GraphicsTest, TextRender) { RunGraphicsTest("TextRender"); }

/* HAM and Extra-Halfbrite colours of the 64 columns drawn by
 * tests/graphics/viewmodes, read from Kickstart 40.68 on an emulated A4000
 * (AGA). Kickstart 34.5 on an A500 shows the same HAM colours, also when HAM
 * is set after OpenScreen(); its chips halve 4 bit components (0x77 where AGA
 * has 0x7f). */
static const uint32_t kEhbColors[64] = {
    0x000000, 0xffffff, 0xff0000, 0x00ff00, 0x0000ff, 0xffff00, 0x00ffff, 0xff00ff,
    0x112233, 0x445566, 0x778899, 0xaabbcc, 0xddeeff, 0x332211, 0x665544, 0x998877,
    0x111111, 0x222222, 0x333333, 0x444444, 0x555555, 0x666666, 0x777777, 0x888888,
    0x99aa00, 0xbb00cc, 0x00ddee, 0xff7733, 0x3377ff, 0x77ff33, 0xcc8844, 0x4488cc,
    0x000000, 0x7f7f7f, 0x7f0000, 0x007f00, 0x00007f, 0x7f7f00, 0x007f7f, 0x7f007f,
    0x081119, 0x222a33, 0x3b444c, 0x555d66, 0x6e777f, 0x191108, 0x332a22, 0x4c443b,
    0x080808, 0x111111, 0x191919, 0x222222, 0x2a2a2a, 0x333333, 0x3b3b3b, 0x444444,
    0x4c5500, 0x5d0066, 0x006e77, 0x7f3b19, 0x193b7f, 0x3b7f19, 0x664422, 0x224466,
};

static const uint32_t kHamColors[64] = {
    0xffffff, 0x66ffff, 0xaabbcc, 0xaa00cc, 0xaa0055, 0xaaaa55, 0xaaaaff, 0x0000ff,
    0x9900ff, 0x665544, 0x663344, 0x663388, 0x66dd88, 0x22dd88, 0xff00ff, 0xcc00ff,
    0xcc0011, 0xcc6611, 0xcc66bb, 0x000000, 0x550000, 0x778899, 0xff8899, 0xff8844,
    0xff9944, 0xff99ee, 0x00ff00, 0x88ff00, 0x332211, 0x332211, 0x332277, 0x33cc77,
    0x11cc77, 0x00ffff, 0xbbffff, 0xbbff00, 0xbb5500, 0xbb55aa, 0xbbffaa, 0x44ffaa,
    0x445566, 0xee5566, 0xee5533, 0xee8833, 0xee88dd, 0xff0000, 0x770000, 0xddeeff,
    0xdd11ff, 0xdd1166, 0xddbb66, 0x00bb66, 0xffff00, 0xaaff00, 0x998877, 0x994477,
    0x994499, 0x99ee99, 0x33ee99, 0x112233, 0xdd2233, 0xdd2222, 0xdd7722, 0xdd77cc,
};

static void CheckViewModeColors(const char *mode, const uint32_t *expected) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Graphics/ViewModes", mode), 0);
    for (int i = 0; i < 500 && lxa_is_running(); i += 10) {
        lxa_run_frames(10);
        char out[256];
        lxa_get_output(out, sizeof(out));
        if (std::string(out).find("READY") != std::string::npos)
            break;
    }
    lxa_run_frames(10);
    lxa_flush_display();
    for (int i = 0; i < 64; i++) {
        uint8_t r = 0, g = 0, b = 0;
        ASSERT_TRUE(lxa_read_pixel_rgb(i * 5 + 2, 100, &r, &g, &b));
        EXPECT_EQ(((uint32_t)r << 16) | (g << 8) | b, expected[i]) << mode << " column " << i;
    }
}

TEST_F(GraphicsTest, ViewModeExtraHalfbrite) { CheckViewModeColors("ehb", kEhbColors); }
TEST_F(GraphicsTest, ViewModeHam) { CheckViewModeColors("ham", kHamColors); }
TEST_F(GraphicsTest, ViewModeHamSetLater) { CheckViewModeColors("late", kHamColors); }

/* User copper lists (tests/graphics/ucoplist): the colours at x of the rows
 * from y on, read from AmigaOS 3.1's display (A4000). */
struct CopRow { int y; const char *runs; };

static void CheckCopperRows(const char *mode, std::vector<CopRow> rows, int height) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Graphics/UCopList", mode), 0);
    for (int i = 0; i < 800 && lxa_is_running(); i += 10) {
        lxa_run_frames(10);
        char out[256];
        lxa_get_output(out, sizeof(out));
        if (std::string(out).find("READY") != std::string::npos)
            break;
    }
    lxa_run_frames(10);
    lxa_flush_display();
    int width = strchr("hi", mode[0]) ? 640 : 320;
    for (size_t r = 0; r < rows.size(); r++) {
        int end = r + 1 < rows.size() ? rows[r + 1].y : height;
        for (int y : { rows[r].y, end - 1 }) {
            std::string got;
            uint32_t prev = 0xffffffff;
            for (int x = 0; x < width; x++) {
                uint8_t cr = 0, cg = 0, cb = 0;
                ASSERT_TRUE(lxa_read_pixel_rgb(x, y, &cr, &cg, &cb));
                uint32_t c = ((uint32_t)(cr >> 4) << 8) | ((cg >> 4) << 4) | (cb >> 4);
                if (c != prev) {
                    char b[32];
                    snprintf(b, sizeof(b), "%s%d:%03x", got.empty() ? "" : " ", x, c);
                    got += b;
                    prev = c;
                }
            }
            EXPECT_EQ(got, rows[r].runs) << mode << " row " << y;
        }
    }
}

TEST_F(GraphicsTest, UserCopperListLores) {
    CheckCopperRows("l", {
        { 20, "0:444 40:fff 80:f80 120:08f 160:444" },
        { 30, "0:f00 40:fff 80:f80 120:08f 160:f00" },
        { 50, "0:0f0 40:123 80:f80 120:08f 160:0f0" },
        { 80, "0:0f0 40:123 80:f80 120:08f 160:00f" },
        { 81, "0:00f 40:123 80:f80 120:08f 160:00f 196:ff0" },
        { 82, "0:ff0 40:123 80:f80 120:08f 160:ff0" },
    }, 200);
}

TEST_F(GraphicsTest, UserCopperListHires) {
    CheckCopperRows("h", {
        { 20, "0:444 80:fff 160:f80 240:08f 320:444" },
        { 30, "0:f00 80:fff 160:f80 240:08f 320:f00" },
        { 50, "0:0f0 80:123 160:f80 240:08f 320:0f0" },
        { 80, "0:0f0 80:123 160:f80 240:08f 320:00f" },
        { 81, "0:00f 80:123 160:f80 240:08f 320:00f 391:ff0" },
        { 82, "0:ff0 80:123 160:f80 240:08f 320:ff0" },
    }, 200);
}

TEST_F(GraphicsTest, UserCopperListInterlaced) {
    CheckCopperRows("i", {
        { 20, "0:444 80:fff 160:f80 240:08f 320:444" },
        { 30, "0:f00 80:fff 160:f80 240:08f 320:f00" },
        { 50, "0:0f0 80:123 160:f80 240:08f 320:0f0" },
        { 80, "0:0f0 80:123 160:f80 240:08f 320:00f" },
        { 82, "0:00f 80:123 160:f80 240:08f 320:00f 391:ff0" },
        { 84, "0:ff0 80:123 160:f80 240:08f 320:ff0" },
    }, 400);
}

TEST_F(GraphicsTest, UserCopperListWaitsOutOfOrder) {
    CheckCopperRows("o", {
        { 20, "0:444 40:fff 80:f80 120:0f0 160:444" },
        { 60, "0:0f0 40:fff 80:f80 120:0f0" },
        { 100, "0:0f0 40:0ff 80:00f 120:0f0" },
        { 199, "0:ff0 40:0ff 80:00f 120:0f0 160:ff0" },
    }, 200);
}

TEST_F(GraphicsTest, UserCopperListBaseColoursChange) {
    CheckCopperRows("r", {
        { 20, "0:777 40:fff 80:f80 120:08f 160:777" },
        { 30, "0:f00 40:fff 80:f80 120:08f 160:f00" },
        { 50, "0:0f0 40:123 80:f80 120:08f 160:0f0" },
        { 80, "0:0f0 40:123 80:f80 120:08f 160:00f" },
        { 81, "0:00f 40:123 80:f80 120:08f 160:00f 196:ff0" },
        { 82, "0:ff0 40:123 80:f80 120:08f 160:ff0" },
    }, 200);
}

TEST_F(GraphicsTest, UserCopperListNotBeforeRethinkDisplay) {
    CheckCopperRows("n", {
        { 20, "0:444 40:fff 80:f80 120:08f 160:444" },
    }, 200);
}

TEST_F(GraphicsTest, UserCopperListFreed) {
    CheckCopperRows("f", {
        { 20, "0:444 40:fff 80:f80 120:08f 160:444" },
    }, 200);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
