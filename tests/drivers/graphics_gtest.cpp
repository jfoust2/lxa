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

/* height > 0: a row stands for all rows down to the next one */
static void CheckDisplayRows(const char *program, const char *mode, std::vector<CopRow> rows, int height) {
    ASSERT_EQ(lxa_load_program(program, mode), 0);
    for (int i = 0; i < 800 && lxa_is_running(); i += 10) {
        lxa_run_frames(10);
        char out[256];
        lxa_get_output(out, sizeof(out));
        if (std::string(out).find("READY") != std::string::npos)
            break;
    }
    lxa_run_frames(10);
    lxa_flush_display();
    int width = 0, sheight = 0, depth = 0;
    ASSERT_TRUE(lxa_get_screen_dimensions(&width, &sheight, &depth));
    for (size_t r = 0; r < rows.size(); r++) {
        int end = !height ? rows[r].y + 1 : r + 1 < rows.size() ? rows[r + 1].y : height;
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

static void CheckCopperRows(const char *mode, std::vector<CopRow> rows, int height) {
    CheckDisplayRows("SYS:Tests/Graphics/UCopList", mode, rows, height);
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

/* The whole picture as a checksum (FNV-1a over the upper four bits of each
 * colour) without the mouse pointer's corner; the values are those of
 * AmigaOS 3.1 on an A4000. */
static void CheckDisplayPicture(const char *program, const char *mode, int w, int h, uint32_t want) {
    ASSERT_EQ(lxa_load_program(program, mode), 0);
    for (int i = 0; i < 1500 && lxa_is_running(); i += 10) {
        lxa_run_frames(10);
        char out[256];
        lxa_get_output(out, sizeof(out));
        if (std::string(out).find("READY") != std::string::npos)
            break;
    }
    lxa_run_frames(3);
    lxa_flush_display();
    int width = 0, height = 0, depth = 0;
    ASSERT_TRUE(lxa_get_screen_dimensions(&width, &height, &depth));
    EXPECT_EQ(width, w) << mode;
    EXPECT_EQ(height, h) << mode;
    uint32_t sum = 2166136261u;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            uint8_t c[3] = { 0, 0, 0 };
            if (x < 24 && y < 22)
                continue;
            ASSERT_TRUE(lxa_read_pixel_rgb(x, y, &c[0], &c[1], &c[2]));
            for (int k = 0; k < 3; k++)
                sum = (sum ^ (uint32_t)(c[k] >> 4)) * 16777619u;
        }
    EXPECT_EQ(sum, want) << program << " " << mode;
}

/* Views of the program's own (tests/graphics/ownview, LoadView()) */
#define OWNVIEW(name, mode, w, h, sum) \
    TEST_F(GraphicsTest, OwnView##name) { CheckDisplayPicture("SYS:Tests/Graphics/OwnView", mode, w, h, sum); }
OWNVIEW(Lores, "0", 320, 200, 0xf383e956u)
OWNVIEW(Hires, "1", 640, 200, 0x5861be3cu)
OWNVIEW(Scrolled, "2", 320, 200, 0x86b56606u)
OWNVIEW(TwoViewPorts, "3", 640, 195, 0x563fe244u)
OWNVIEW(Interlaced, "4", 320, 400, 0x66785e90u)
OWNVIEW(Offset, "5", 300, 150, 0x060cc3a8u)
OWNVIEW(Colours32, "6", 320, 200, 0x7ab4102au)
OWNVIEW(Colours256, "7", 320, 200, 0x0e250152u)
OWNVIEW(Ham, "8", 320, 200, 0x5551fa16u)
OWNVIEW(DualPlayfield, "9", 320, 200, 0x82b3a296u)
OWNVIEW(UserCopperList, "10", 320, 200, 0x7c2cbb90u)

/* Gels shown by hardware sprites (tests/graphics/vsprites) */
#define VSPRITES(name, mode, w, h, sum) \
    TEST_F(GraphicsTest, VSprites##name) { CheckDisplayPicture("SYS:Tests/Graphics/VSprites", mode, w, h, sum); }
VSPRITES(Lores, "a", 320, 200, 0x5a0b504du)
VSPRITES(Hires, "b", 640, 200, 0x2b9ed2ddu)
VSPRITES(TenColoursInALine, "c", 320, 200, 0x66c15fa5u)
VSPRITES(OneColourInALine, "d", 320, 200, 0xaaf4ca45u)
VSPRITES(Interlaced, "e", 320, 400, 0x09c87175u)
VSPRITES(Reused, "f", 320, 200, 0xb2d56a21u)
VSPRITES(Overlapping, "g", 320, 200, 0xfbb55265u)
VSPRITES(AllSprites, "h", 320, 200, 0xadc2cdc5u)
VSPRITES(NotRemade, "i", 320, 200, 0x82dd31c5u)
VSPRITES(OneSprite, "j", 320, 200, 0x09a6faadu)
VSPRITES(OnePair, "k", 320, 200, 0x62896885u)
VSPRITES(AtTheEdges, "l", 320, 200, 0xfead9a99u)

/* Swapped screen bitmaps (tests/graphics/dblbuf), read from AmigaOS 3.1's display */
TEST_F(GraphicsTest, DoubleBufferShown) {
    CheckDisplayRows("SYS:Tests/Graphics/DblBuf", "a", { { 20, "0:444" }, { 40, "0:444 120:f80 160:444" }, { 80, "0:444" } }, 200);
}
TEST_F(GraphicsTest, DoubleBufferShownAndBack) {
    CheckDisplayRows("SYS:Tests/Graphics/DblBuf", "b", { { 20, "0:444" }, { 40, "0:444 40:fff 80:444 200:08f 240:444" }, { 80, "0:444" } }, 200);
}
TEST_F(GraphicsTest, DoubleBufferNeedsMakeScreen) {
    CheckDisplayRows("SYS:Tests/Graphics/DblBuf", "n", { { 20, "0:444" }, { 40, "0:444 40:fff 80:444" }, { 80, "0:444" } }, 200);
}
TEST_F(GraphicsTest, DoubleBufferScreenBuffer) {
    CheckDisplayRows("SYS:Tests/Graphics/DblBuf", "s", { { 20, "0:444" }, { 40, "0:444 40:fff 80:444 200:08f 240:444" }, { 80, "0:444" } }, 200);
}
TEST_F(GraphicsTest, DoubleBufferRemakeDisplayColorMap) {
    CheckDisplayRows("SYS:Tests/Graphics/DblBuf", "r", { { 20, "0:123" }, { 40, "0:123 40:ff0 80:123" }, { 80, "0:123" } }, 200);
}

/* Hardware sprites (tests/graphics/sprites): rows of AmigaOS 3.1's display,
 * below the mouse pointer. */
TEST_F(GraphicsTest, SpritesLores) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "l", {
        { 26, "0:444" },
        { 41, "0:444 38:eec 54:444" },
        { 43, "0:444 38:eec 42:000 46:444 50:e44 54:444 73:777 77:666 81:444 85:555 89:444 110:777 126:444" },
        { 44, "0:444 38:eec 42:000 46:444 50:e44 54:444 73:777 77:666 81:444 85:555 89:444 110:777 114:666 118:444 122:555 126:444 145:bbb 161:444" },
        { 46, "0:444 38:eec 42:000 46:444 50:e44 54:444 73:777 77:666 81:444 85:555 89:444 110:777 114:666 118:444 122:555 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444" },
        { 48, "0:444 38:eec 42:000 46:444 50:e44 54:444 73:777 77:666 81:444 85:555 89:444 110:777 114:666 118:444 122:555 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 49, "0:444 38:eec 54:444 73:777 77:666 81:444 85:555 89:444 110:777 114:666 118:444 122:555 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 51, "0:444 73:777 89:444 110:777 114:666 118:444 122:555 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 52, "0:444 110:777 114:666 118:444 122:555 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 54, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 56, "0:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 57, "0:444 182:bbb 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 60, "0:444 217:fff 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 62, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesHires) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "h", {
        { 26, "0:444" },
        { 41, "0:444 76:eec 108:444" },
        { 43, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 252:444" },
        { 44, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 322:444" },
        { 46, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444" },
        { 48, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 49, "0:444 76:eec 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 51, "0:444 146:777 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 52, "0:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 54, "0:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 56, "0:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 57, "0:444 364:bbb 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 60, "0:444 434:fff 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 62, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesInterlaced) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "i", {
        { 26, "0:444" },
        { 82, "0:444 76:eec 108:444" },
        { 86, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 252:444" },
        { 90, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 396:444" },
        { 92, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 466:444" },
        { 96, "0:444 76:eec 84:000 92:444 100:e44 108:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 100, "0:444 146:777 154:666 162:444 170:555 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 102, "0:444 146:777 178:444 220:777 228:666 236:444 244:555 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 106, "0:444 220:777 252:444 290:bbb 292:444 320:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 110, "0:444 290:bbb 322:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 112, "0:444 364:bbb 372:aaa 380:444 388:999 396:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 116, "0:444 434:fff 442:eee 450:444 458:ddd 466:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 120, "0:444 508:fff 516:eee 524:444 532:ddd 540:444" },
        { 124, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesOverlap) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "o", {
        { 26, "0:444" },
        { 53, "0:444 57:eec 73:444" },
        { 56, "0:444 57:eec 61:000 65:777 69:e44 73:777 79:444" },
        { 59, "0:444 57:eec 61:000 65:777 67:666 69:e44 73:777 75:555 79:777 85:444" },
        { 61, "0:444 57:eec 73:666 75:555 79:444 81:555 85:444" },
        { 63, "0:444 63:777 67:666 71:777 73:666 75:555 79:444 81:555 85:444 90:bbb 91:444" },
        { 66, "0:444 69:777 73:666 77:444 81:555 85:aaa 89:444 90:bbb 91:444 93:999 97:444" },
        { 68, "0:444 69:777 73:666 77:444 81:555 85:aaa 89:fff 90:bbb 91:fff 93:999 97:fff 103:444" },
        { 70, "0:444 75:bbb 76:444 81:bbb 85:aaa 89:fff 90:bbb 91:eee 93:999 97:444 99:ddd 103:444" },
        { 72, "0:444 75:bbb 76:444 81:bbb 85:aaa 89:fff 90:bbb 91:eee 93:999 97:eee 99:ddd 103:444 105:ddd 109:444" },
        { 74, "0:444 81:bbb 85:aaa 89:fff 91:eee 93:999 97:eee 99:ddd 103:444 105:ddd 109:444" },
        { 78, "0:444 87:fff 91:eee 95:fff 97:eee 99:ddd 103:444 105:ddd 109:444" },
        { 82, "0:444 93:fff 97:eee 101:444 105:ddd 109:444" },
        { 86, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesAttached) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "a", {
        { 26, "0:444" },
        { 50, "0:444 51:fff 67:444 71:bbb 87:444" },
        { 51, "0:444 51:fff 55:aaa 59:444 63:555 67:444 71:bbb 72:444 86:bbb 87:444" },
        { 52, "0:444 51:fff 55:aaa 59:444 63:555 67:444 71:eec 72:444 86:eec 87:444 92:ccc 108:444" },
        { 53, "0:444 51:fff 55:aaa 59:444 63:555 67:444 71:eec 72:444 86:eec 87:444 92:ccc 96:888 100:444" },
        { 59, "0:444 51:fff 55:bbb 59:eec 63:777 67:444 71:eec 72:444 86:eec 87:444 92:ccc 96:888 100:444" },
        { 60, "0:444 51:ccc 67:444 71:eec 72:444 86:eec 87:444 92:ccc 96:888 100:444" },
        { 61, "0:444 71:eec 87:444 92:ccc 96:888 100:444" },
        { 62, "0:444 92:ccc 96:888 100:444" },
        { 64, "0:444 92:ccc 108:444" },
        { 65, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesDataWrittenDirectly) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "p", {
        { 26, "0:444" },
        { 40, "0:444 21:eec 37:444 61:777 77:444 101:777 117:444 141:bbb 157:444 221:fff 237:444" },
        { 41, "0:444 21:eec 25:000 29:444 33:e44 37:444 61:777 65:666 69:444 73:555 77:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444 221:fff 225:eee 229:444 233:ddd 237:444" },
        { 42, "0:444 22:e44 23:444 24:e44 25:444 26:e44 27:444 28:e44 29:444 30:e44 31:444 32:e44 33:444 34:e44 35:444 36:e44 37:444 61:777 65:666 69:444 73:555 77:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444 221:fff 225:eee 229:444 233:ddd 237:444" },
        { 43, "0:444 21:eec 25:000 29:444 33:e44 37:444 61:777 65:666 69:444 73:555 77:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444 221:fff 225:eee 229:444 233:ddd 237:444" },
        { 48, "0:444 21:eec 37:444 61:777 65:666 69:444 73:555 77:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444" },
        { 49, "0:444 61:777 77:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444" },
        { 50, "0:444 101:777 102:444 116:777 117:444 141:bbb 145:aaa 149:444 153:999 157:444" },
        { 51, "0:444 141:bbb 145:aaa 149:444 153:999 157:444" },
        { 53, "0:444" },
        { 60, "0:444 128:fff 132:eee 136:444 140:ddd 144:444" },
        { 64, "0:444" },
        { 90, "0:444 128:fff 144:444" },
        { 100, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesFreed) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "f", {
        { 26, "0:444" },
        { 44, "0:444 145:bbb 161:444" },
        { 45, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 198:444" },
        { 46, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444" },
        { 47, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 233:444 254:fff 270:444" },
        { 48, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 55, "0:444 145:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 56, "0:444 182:bbb 186:aaa 190:444 194:999 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 57, "0:444 182:bbb 198:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 58, "0:444 217:fff 221:eee 225:444 229:ddd 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 60, "0:444 217:fff 233:444 254:fff 258:eee 262:444 266:ddd 270:444" },
        { 61, "0:444 254:fff 270:444" },
        { 62, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesOverAnotherScreen) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "b", {
        { 26, "0:fff" },
        { 41, "0:fff 76:eec 108:fff" },
        { 42, "0:fff 76:eec 84:000 92:fff 100:e44 108:fff 146:777 178:fff" },
        { 44, "0:fff 76:eec 84:000 92:fff 100:e44 108:fff 146:777 154:666 162:fff 170:555 178:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 322:fff" },
        { 45, "0:fff 76:eec 84:000 92:fff 100:e44 108:fff 146:777 154:666 162:fff 170:555 178:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 396:fff" },
        { 48, "0:fff 76:eec 84:000 92:fff 100:e44 108:fff 146:777 154:666 162:fff 170:555 178:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 49, "0:fff 76:eec 108:fff 146:777 154:666 162:fff 170:555 178:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 51, "0:fff 146:777 178:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 52, "0:fff 220:777 228:666 236:fff 244:555 252:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 54, "0:fff 290:bbb 292:fff 320:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 55, "0:fff 290:bbb 322:fff 364:bbb 372:aaa 380:fff 388:999 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 57, "0:fff 364:bbb 396:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 58, "0:fff 442:eee 450:fff 458:ddd 466:fff 516:eee 524:fff 532:ddd 540:fff" },
        { 61, "0:fff" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesExtended) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "E", {
        { 26, "0:444" },
        { 60, "0:444 100:555 116:444" },
        { 62, "0:444 100:555 103:777 116:444" },
        { 64, "0:444 100:555 103:777 106:666 112:777 116:444" },
        { 68, "0:444 100:555 103:777 116:444" },
        { 70, "0:444 100:555 116:444" },
        { 72, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesExtendedWide) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "W", {
        { 26, "0:444" },
        { 60, "0:444 100:555 132:444" },
        { 62, "0:444 100:555 103:777 128:555 132:444" },
        { 64, "0:444 100:555 103:777 106:666 112:777 128:555 132:444" },
        { 68, "0:444 100:555 103:777 128:555 132:444" },
        { 70, "0:444 100:555 132:444" },
        { 72, "0:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesAtTheEdges) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "e", {
        { 26, "0:444" },
        { 30, "0:eec 9:444 313:777" },
        { 31, "0:000 1:444 5:e44 9:444 313:777 317:666" },
        { 38, "0:eec 9:444 313:777 317:666" },
        { 39, "0:444 313:777" },
        { 40, "0:444" },
        { 60, "0:444 1:fff 17:444 305:fff" },
        { 61, "0:444 1:fff 5:eee 9:444 13:ddd 17:444 305:fff 309:eee 313:444 317:ddd" },
        { 73, "0:444 1:fff 17:444 305:fff 309:eee 313:444 317:ddd" },
        { 74, "0:444 305:fff" },
        { 75, "0:444" },
        { 194, "0:444 141:bbb 157:444" },
        { 195, "0:444 141:bbb 142:444 156:bbb 157:444" },
    }, 0);
}

TEST_F(GraphicsTest, SpritesOwnColours) {
    CheckDisplayRows("SYS:Tests/Graphics/Sprites", "c", {
        { 26, "0:444" },
        { 41, "0:444 38:00f 54:444" },
        { 43, "0:444 38:00f 42:0f0 46:444 50:f00 54:444 73:777 77:666 81:444 85:ff0 89:444 110:777 126:444" },
        { 44, "0:444 38:00f 42:0f0 46:444 50:f00 54:444 73:777 77:666 81:444 85:ff0 89:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 161:444" },
        { 46, "0:444 38:00f 42:0f0 46:444 50:f00 54:444 73:777 77:666 81:444 85:ff0 89:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444" },
        { 48, "0:444 38:00f 42:0f0 46:444 50:f00 54:444 73:777 77:666 81:444 85:ff0 89:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 49, "0:444 38:00f 54:444 73:777 77:666 81:444 85:ff0 89:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 51, "0:444 73:777 89:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 52, "0:444 110:777 114:666 118:444 122:ff0 126:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 54, "0:444 145:bbb 146:444 160:bbb 161:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 56, "0:444 182:bbb 186:aaa 190:444 194:999 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 57, "0:444 182:bbb 198:444 217:0ff 221:eee 225:444 229:ddd 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 60, "0:444 217:0ff 233:444 254:0ff 258:eee 262:444 266:ddd 270:444" },
        { 62, "0:444" },
    }, 0);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
