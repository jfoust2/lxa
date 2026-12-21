/**
 * screenstack_gtest.cpp - a short screen in front of the Workbench
 *
 * The ScreenStack sample opens a 320x60 lores screen at TopEdge 150.  A
 * monitor shows the Workbench above it; lxa_capture_view() captures the
 * display as a monitor shows it, in hires interlaced pixels (two rows per
 * line).  AmigaOS 3.1 (A4000 PAL, Copperline screenshots): the Workbench down
 * to line 147, lines 148-149 and everything below the screen's last line in
 * the screen's colour 0 (red), the screen from line 150.  Clicks reach the
 * window on the short screen in its coordinates; MoveScreen() moves the
 * picture.
 */

#include "lxa_test.h"

using namespace lxa::testing;

class ScreenStackTest : public LxaUITest {
protected:
    void SetUp() override {
        LxaUITest::SetUp();
        ASSERT_EQ(lxa_load_program("SYS:ScreenStack", ""), 0) << "Failed to load ScreenStack";
        ASSERT_TRUE(WaitForOutputText("ScreenStack: open top 150"))
            << "ScreenStack did not open its screen: " << GetOutput();
        RunFrames(10);
    }

    bool WaitForOutputText(const std::string& text, int frames = 500) {
        for (int i = 0; i < frames; i++) {
            if (GetOutput().find(text) != std::string::npos)
                return true;
            RunFrames(1);
        }
        return false;
    }

    RgbImage View(const char *name) {
        std::string path = ::testing::TempDir() + "screenstack_" + name + ".png";
        EXPECT_TRUE(lxa_capture_view(path.c_str()));
        return LoadPng(path);
    }

    static std::string Px(const RgbImage& im, int x, int y) {
        if (x < 0 || y < 0 || x >= im.width || y >= im.height)
            return "outside";
        size_t o = ((size_t)y * im.width + x) * 3;
        char buf[32];
        snprintf(buf, sizeof(buf), "%d,%d,%d", im.pixels[o], im.pixels[o + 1], im.pixels[o + 2]);
        return buf;
    }
};

static const char *RED = "255,0,0";
static const char *GREEN = "0,255,0";
static const char *BLACK = "0,0,0";

TEST_F(ScreenStackTest, WorkbenchShowsAboveTheShortScreen) {
    RgbImage im = View("open");
    ASSERT_EQ(im.width, 640);
    ASSERT_EQ(im.height, 512);
    EXPECT_NE(Px(im, 600, 2 * 147), RED) << "line 147 is the Workbench";
    EXPECT_EQ(Px(im, 600, 2 * 148), RED) << "two lines above the screen in its colour 0";
    EXPECT_EQ(Px(im, 600, 2 * 149 + 1), RED);
    EXPECT_EQ(Px(im, 400, 2 * 150), BLACK) << "the screen's title bar starts at line 150";
    EXPECT_EQ(Px(im, 200, 2 * 180), GREEN) << "lores x 100, screen line 30";
    EXPECT_EQ(Px(im, 200, 2 * 215), RED) << "below the screen: its colour 0";
    EXPECT_EQ(Px(im, 600, 511), RED);
}

TEST_F(ScreenStackTest, ClicksReachTheShortScreenAndMoveScreenMovesIt) {
    Click(100, 180);
    ASSERT_TRUE(WaitForOutputText("ScreenStack: moved top 100")) << GetOutput();
    EXPECT_NE(GetOutput().find("ScreenStack: click 100 18"), std::string::npos) << GetOutput();
    RunFrames(5);

    RgbImage im = View("moved");
    EXPECT_NE(Px(im, 600, 2 * 97), RED) << "line 97 is the Workbench";
    EXPECT_EQ(Px(im, 600, 2 * 98), RED);
    EXPECT_EQ(Px(im, 400, 2 * 100), BLACK) << "the title bar moved to line 100";
    EXPECT_EQ(Px(im, 200, 2 * 130), GREEN);

    Click(100, 140);
    EXPECT_TRUE(WaitForOutputText("ScreenStack: click 100 28")) << GetOutput();
    EXPECT_TRUE(lxa_wait_exit(5000));
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
