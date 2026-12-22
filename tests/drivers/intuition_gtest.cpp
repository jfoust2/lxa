/**
 * intuition_gtest.cpp - Google Test suite for Intuition library functions
 */

#include "lxa_test.h"
#include "windowrules_ref.h"

using namespace lxa::testing;

class IntuitionTest : public LxaUITest {
protected:
    void SetUp() override {
        LxaUITest::SetUp();
    }

    void RunIntuitionTest(const char* name, int timeout_ms = 5000) {
        std::string path = "SYS:Tests/Intuition/" + std::string(name);
        int result = lxa_load_program(path.c_str(), "");
        ASSERT_EQ(result, 0) << "Failed to load program " << path;
        
        // Some tests are interactive and need clicks
        if (strcmp(name, "MenuSelect") == 0) {
            ASSERT_TRUE(WaitForWindows(1, 5000));
            ASSERT_TRUE(GetWindowInfo(0, &window_info));
            
            // Wait for program to reach Test 3
            char buffer[16384];
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "--- Test 3: Simulate menu selection")) break;
            }
            
            // Menu bar is at the top of the screen
            // File menu title is at LeftEdge=5, Width=50. BeatX=0.
            // On custom screen, BarHBorder is usually 0 if not specified.
            int barX = 5 + 25; 
            int barY = 5;
            
            // RMB Down
            lxa_inject_mouse(barX, barY, LXA_MOUSE_RIGHT, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20);
            
            // Move to Open item (menu 0, item 0)
            // BarHeight is usually 11. Item 1 is at TopEdge=0, Height=10.
            int itemX = 5 + 40; // BeatX+Width/2
            int itemY = 11 + 1 + 5; // BarHeight + 1 + TopEdge + Height/2
            lxa_inject_mouse(itemX, itemY, LXA_MOUSE_RIGHT, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(20);
            
            // RMB Up (Selects item)
            lxa_inject_mouse(itemX, itemY, 0, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20);
        } else if (strcmp(name, "Validation") == 0) {
            // Wait for window
            ASSERT_TRUE(WaitForWindows(1, 5000));
            ASSERT_TRUE(GetWindowInfo(0, &window_info));
            
            // Check window size
            EXPECT_EQ(window_info.width, 300);
            EXPECT_EQ(window_info.height, 150);
            
            // Check screen info
            lxa_screen_info_t screen_info;
            ASSERT_TRUE(lxa_get_screen_info(&screen_info));
            EXPECT_EQ(screen_info.width, 640);
            EXPECT_EQ(screen_info.height, 200);
            EXPECT_EQ(screen_info.depth, 2);
            
            // Wait for the Amiga program to finish drawing content.
            // The program prints "OK: Content rendered" after RectFill/Text.
            // We must wait for this before checking pixels, because OpenWindow()
            // may take variable amounts of CPU cycles (e.g. creating system gadgets).
            char buffer[16384];
            while (true) {
                lxa_run_cycles(500);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "OK: Content rendered")) break;
            }
            
            // Flush display to convert planar bitmap to chunky pixels WITHOUT
            // running more Amiga cycles (which would let the program close the
            // screen before we can check the pixels).
            lxa_flush_display();
            EXPECT_GT(lxa_get_content_pixels(), 0) << "Expected some rendered content";
        } else if (strcmp(name, "DisplayAlert") == 0) {
            /* DisplayAlert() blocks until a mouse button answers it */
            static const struct { const char *ready; int button; } alerts[] = {
                { "READY: alert 1", LXA_MOUSE_LEFT },
                { "READY: alert 2", LXA_MOUSE_RIGHT },
                { "READY: alert 3", LXA_MOUSE_LEFT },
            };
            char buffer[16384];
            for (const auto &a : alerts) {
                for (int i = 0; i < 2000; i++) {
                    lxa_run_cycles(10000);
                    lxa_get_output(buffer, sizeof(buffer));
                    if (strstr(buffer, a.ready)) break;
                }
                ASSERT_NE(strstr(buffer, a.ready), nullptr) << "no " << a.ready;
                RunCyclesWithVBlank(5, 50000);
                if (&a == &alerts[0]) {
                    /* the alert display of 3.1: a frame in pen 2 around the
                     * alert's lines, black inside, the text in pen 1 (front
                     * screen, pen indices: LXASNAP1) */
                    std::string snap = ::testing::TempDir() + "alert.snap";
                    int w = 0, h = 0;
                    std::vector<unsigned char> px;
                    auto capture = [&]() -> bool {
                        int depth = 0, ncolors = 0;
                        if (!lxa_capture_screen_indexed(snap.c_str()))
                            return false;
                        FILE *f = fopen(snap.c_str(), "rb");
                        if (!f)
                            return false;
                        bool ok = fscanf(f, "LXASNAP1 %d %d %d %d", &w, &h, &depth, &ncolors) == 4;
                        if (ok) {
                            fgetc(f);
                            fseek(f, ncolors * 3, SEEK_CUR);
                            px.assign((size_t)w * h, 0);
                            ok = fread(px.data(), 1, px.size(), f) == px.size();
                        }
                        fclose(f);
                        /* the frame's right side and the text are drawn last */
                        return ok && w == 640 && h >= 40 && px[640 + 2] == 2
                               && px[20 * 640 + 637] == 2 && px[30 * 640 + 300] == 0;
                    };
                    bool shown = false;
                    for (int i = 0; i < 50 && !shown; i++) {
                        RunCyclesWithVBlank(2, 50000);
                        shown = capture();
                    }
                    ASSERT_TRUE(shown) << "no alert display (frame)";
                    RunCyclesWithVBlank(5, 50000);   /* the text */
                    ASSERT_TRUE(capture());
                    auto pen = [&](int x, int y) { return (int)px[(size_t)y * w + x]; };
                    EXPECT_EQ(pen(2, 1), 2) << "alert frame (top left)";
                    EXPECT_EQ(pen(637, 20), 2) << "alert frame (right)";
                    EXPECT_EQ(pen(300, 37), 2) << "alert frame (bottom, height 40)";
                    EXPECT_EQ(pen(300, 30), 0) << "inside the alert";
                    EXPECT_EQ(pen(300, 120), 0) << "below the alert: the rest of the display is black";
                    int text = 0;
                    for (int y = 9; y < 18; y++)
                        for (int x = 30; x < 130; x++)
                            text += pen(x, y) == 1;
                    EXPECT_GT(text, 30) << "alert text \"Test alert\" at x 32, baseline 16";
                }
                lxa_inject_mouse(100, 50, a.button, LXA_EVENT_MOUSEBUTTON);
                RunCyclesWithVBlank(5, 50000);
                lxa_inject_mouse(100, 50, 0, LXA_EVENT_MOUSEBUTTON);
                RunCyclesWithVBlank(5, 50000);
            }
        } else if (strcmp(name, "IDCMPDeltaMove") == 0) {
            ASSERT_TRUE(WaitForWindows(1, 5000));
            ASSERT_TRUE(GetWindowInfo(0, &window_info));

            /* Wait for the m68k program to be ready for mouse injection */
            char buffer[16384];
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "READY: inject mouse moves")) break;
            }

            /* First establish a baseline position so the delta calculation
             * has a valid "previous" reference */
            int baseX = window_info.x + 100;
            int baseY = window_info.y + 50;
            lxa_inject_mouse(baseX, baseY, 0, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(10, 50000);

            /* Now move by a known delta (+10, +5) */
            lxa_inject_mouse(baseX + 10, baseY + 5, 0, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(20, 50000);

            /* Wait for "READY: inject absolute moves" for Test 2 */
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "READY: inject absolute moves")) break;
            }

            /* Inject another move for absolute mode */
            lxa_inject_mouse(baseX + 30, baseY + 20, 0, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(20, 50000);
        } else if (strcmp(name, "IDCMPSizeVerify") == 0) {
            ASSERT_TRUE(WaitForWindows(1, 5000));
            ASSERT_TRUE(GetWindowInfo(0, &window_info));

            /* Wait for the m68k program to be ready */
            char buffer[16384];
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "READY: click sizing gadget")) break;
            }

            /* Click+drag the sizing gadget (bottom-right corner).
             * SIZEBBOTTOM means the gadget is at the bottom edge. */
            int sizeX = window_info.x + window_info.width - 5;
            int sizeY = window_info.y + window_info.height - 5;

            /* LMB down on the size gadget triggers SIZEVERIFY */
            lxa_inject_mouse(sizeX, sizeY, LXA_MOUSE_LEFT, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);

            /* Drag slightly to trigger the resize */
            lxa_inject_mouse(sizeX + 10, sizeY + 10, LXA_MOUSE_LEFT, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(10, 50000);

            /* Release */
            lxa_inject_mouse(sizeX + 10, sizeY + 10, 0, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);

            /* Wait for Test 2 ready */
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "READY: click sizing gadget again")) break;
            }

            /* Click size gadget again — should NOT produce SIZEVERIFY */
            sizeX = window_info.x + window_info.width - 5;
            sizeY = window_info.y + window_info.height - 5;
            lxa_inject_mouse(sizeX, sizeY, LXA_MOUSE_LEFT, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);
            lxa_inject_mouse(sizeX + 5, sizeY + 5, LXA_MOUSE_LEFT, LXA_EVENT_MOUSEMOVE);
            RunCyclesWithVBlank(10, 50000);
            lxa_inject_mouse(sizeX + 5, sizeY + 5, 0, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);
        } else if (strcmp(name, "IDCMPMenuVerify") == 0) {
            ASSERT_TRUE(WaitForWindows(1, 5000));
            ASSERT_TRUE(GetWindowInfo(0, &window_info));

            /* Wait for the m68k program to be ready */
            char buffer[16384];
            while (true) {
                lxa_run_cycles(10000);
                lxa_get_output(buffer, sizeof(buffer));
                if (strstr(buffer, "READY: press RMB")) break;
            }

            /* RMB press at the menu bar area to trigger MENUVERIFY */
            int menuX = window_info.x + 30;
            int menuY = 5;  /* menu bar is at top of screen */
            lxa_inject_mouse(menuX, menuY, LXA_MOUSE_RIGHT, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);

            /* Release RMB to dismiss menu */
            lxa_inject_mouse(menuX, menuY, 0, LXA_EVENT_MOUSEBUTTON);
            RunCyclesWithVBlank(20, 50000);
        } else if (strcmp(name, "ScreenManipulation") == 0) {
            timeout_ms = 10000;
        } else if (strcmp(name, "WindowManipulation") == 0) {
            timeout_ms = 30000;  /* waits for deferred window operations */
        }
        
        lxa_run_until_exit(timeout_ms);
        
        std::string output = GetOutput();
        
        if (result != 0 || output.find("FAIL:") != std::string::npos) {
            SCOPED_TRACE("Test Output:\n" + output);
        }

        EXPECT_EQ(result, 0) << "Test " << name << " exited with non-zero code";
        
        bool passed = (output.find("PASS") != std::string::npos) || 
                      (output.find("SUCCESS") != std::string::npos) ||
                      (output.find("All tests passed!") != std::string::npos) ||
                      (output.find("All gadget class tests passed!") != std::string::npos) ||
                      (output.find("All Tests Completed") != std::string::npos) ||
                      (output.find("Done.") != std::string::npos);
        
        EXPECT_TRUE(passed) << "Test " << name << " did not report success";
    }
};

class DrawingHelpersDriverTest : public LxaUITest {
protected:
    void SetUp() override {
        config.rootless = false;
        LxaUITest::SetUp();
        ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/DrawingHelpers", ""), 0);
        ASSERT_TRUE(WaitForWindows(1, 5000));
        ASSERT_TRUE(GetWindowInfo(0, &window_info));
        /* Do NOT call WaitForEventLoop here — this is a linear program
         * that draws, pauses, and exits.  With LOG_INFO the program runs
         * so fast that a large cycle budget causes it to reach CloseScreen
         * before we can read pixels. */
    }
};

class RequesterBasicDriverTest : public LxaUITest {
protected:
    void SetUp() override {
        LxaUITest::SetUp();
        ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/RequesterBasic", ""), 0);
        ASSERT_TRUE(WaitForWindows(1, 5000));
        WaitForEventLoop(100, 10000);
    }
};

TEST_F(IntuitionTest, BOOPSI) { RunIntuitionTest("BOOPSI"); }
TEST_F(IntuitionTest, BOOPSI_IC) { RunIntuitionTest("BOOPSI_IC"); }
TEST_F(IntuitionTest, DisplayAlert) { RunIntuitionTest("DisplayAlert"); }
TEST_F(IntuitionTest, DrawingHelpers) { RunIntuitionTest("DrawingHelpers"); }
TEST_F(IntuitionTest, GadgetClick) { RunIntuitionTest("GadgetClick"); }
TEST_F(IntuitionTest, GadgetRefresh) { RunIntuitionTest("GadgetRefresh"); }
TEST_F(IntuitionTest, GadgetClass) { RunIntuitionTest("GadgetClass"); }
TEST_F(IntuitionTest, GfxBaseFields) { RunIntuitionTest("GfxBaseFields"); }
TEST_F(IntuitionTest, IDCMP) { RunIntuitionTest("IDCMP"); }
TEST_F(IntuitionTest, IDCMPDeltaMove) { RunIntuitionTest("IDCMPDeltaMove"); }
TEST_F(IntuitionTest, IDCMPInput) { RunIntuitionTest("IDCMPInput"); }
TEST_F(IntuitionTest, IDCMPMenuVerify) { RunIntuitionTest("IDCMPMenuVerify"); }
TEST_F(IntuitionTest, IDCMPReqSet) { RunIntuitionTest("IDCMPReqSet"); }
TEST_F(IntuitionTest, IDCMPSizeVerify) { RunIntuitionTest("IDCMPSizeVerify"); }
TEST_F(IntuitionTest, InvalidArgs) { RunIntuitionTest("InvalidArgs"); }
TEST_F(IntuitionTest, MenuSelect) { RunIntuitionTest("MenuSelect"); }
TEST_F(IntuitionTest, MenuStrip) { RunIntuitionTest("MenuStrip"); }
TEST_F(IntuitionTest, PointerInput) { RunIntuitionTest("PointerInput"); }
TEST_F(IntuitionTest, RequesterBasic) { GTEST_SKIP() << "RequesterBasic has dedicated interactive coverage"; }
TEST_F(IntuitionTest, ScreenBasic) { RunIntuitionTest("ScreenBasic"); }
TEST_F(IntuitionTest, ScreenManipulation) { RunIntuitionTest("ScreenManipulation"); }
TEST_F(IntuitionTest, Validation) { RunIntuitionTest("Validation"); }
TEST_F(IntuitionTest, WindowBasic) { RunIntuitionTest("WindowBasic"); }
TEST_F(IntuitionTest, WindowManipulation) { RunIntuitionTest("WindowManipulation"); }

TEST_F(RequesterBasicDriverTest, SystemRequesterCancelAndConfirm) {
    /* Test 4 sync point: wait for READY: requester1_negative. SysReqHandler is
     * blocking on Wait() for a GADGETUP on the negative ("Cancel") gadget.
     *
     * Note: BuildSysRequest windows do NOT have WFLG_CLOSEGADGET, so we must
     * click the negative gadget rather than a close gadget. The requester has
     * exactly two gadgets: FirstGadget (positive/"Retry", index 0) and
     * FirstGadget->NextGadget (negative/"Cancel", index 1). */
    std::string output;
    bool saw_ready1 = false;
    for (int i = 0; i < 200; i++) {
        RunCyclesWithVBlank(5, 50000);
        output = GetOutput();
        if (output.find("READY: requester1_negative") != std::string::npos) {
            saw_ready1 = true;
            break;
        }
    }
    ASSERT_TRUE(saw_ready1) << output;

    ASSERT_TRUE(WaitForWindows(2, 5000));

    /* Click the negative gadget (index 1) in the requester (window index 1). */
    ASSERT_TRUE(ClickGadget(1, 1)) << "Failed to click negative gadget in requester 1";

    bool saw_cancel = false;
    for (int i = 0; i < 100; i++) {
        RunCyclesWithVBlank(10, 50000);
        output = GetOutput();
        if (output.find("OK: SysReqHandler returns the negative gadget's ID") != std::string::npos) {
            saw_cancel = true;
            break;
        }
    }
    EXPECT_TRUE(saw_cancel) << output;

    /* Test 5 sync point: wait for READY: requester2_positive. */
    bool saw_ready2 = false;
    for (int i = 0; i < 200; i++) {
        RunCyclesWithVBlank(5, 50000);
        output = GetOutput();
        if (output.find("READY: requester2_positive") != std::string::npos) {
            saw_ready2 = true;
            break;
        }
    }
    ASSERT_TRUE(saw_ready2) << output;

    ASSERT_TRUE(WaitForWindows(2, 5000));

    /* Click the positive gadget (index 0) in the requester (window index 1). */
    ASSERT_TRUE(ClickGadget(0, 1)) << "Failed to click positive gadget in requester 2";

    EXPECT_TRUE(lxa_wait_exit(10000));

    output = GetOutput();
    EXPECT_NE(output.find("OK: SysReqHandler returns the gadget ID"), std::string::npos)
        << output;
    EXPECT_NE(output.find("OK: FreeSysRequest closed the system requester"), std::string::npos)
        << output;
    EXPECT_NE(output.find("PASS: requester_basic all tests completed"), std::string::npos)
        << output;
}

TEST_F(DrawingHelpersDriverTest, RendersAndErasesContent) {
    std::string output;
    bool saw_before_erase = false;

    for (int i = 0; i < 40; i++) {
        RunCyclesWithVBlank(2, 50000);
        output = GetOutput();
        if (output.find("READY: before erase") != std::string::npos) {
            saw_before_erase = true;
            break;
        }
    }

    ASSERT_TRUE(saw_before_erase) << output;

    lxa_flush_display();

    EXPECT_GT(CountContentPixels(
                  window_info.x + 10,
                  window_info.y + 10,
                  window_info.x + 34,
                  window_info.y + 22,
                  0),
              20)
        << "Expected DrawBorder output to be visible";

    EXPECT_GT(CountContentPixels(
                  window_info.x + 10,
                  window_info.y + 30,
                  window_info.x + 60,
                  window_info.y + 42,
                  0),
              10)
        << "Expected PrintIText output to be visible";

    EXPECT_GT(CountContentPixels(
                  window_info.x + 60,
                  window_info.y + 20,
                  window_info.x + 75,
                  window_info.y + 27,
                  0),
              18)
        << "Expected DrawImage chain output to be visible before EraseImage";

    /* AmigaOS 3.1 reference: DrawImageState() ignores the state for
     * standard images (drawn like DrawImage()) */
    EXPECT_EQ(ReadPixel(window_info.x + 90, window_info.y + 20), 1)
        << "Expected the standard image's set pixel";
    EXPECT_EQ(ReadPixel(window_info.x + 91, window_info.y + 21), 0)
        << "Expected the standard image's clear pixel";

    /* The sample waits Delay(50) (1 s of emulated time) before erasing;
     * allow up to 2 s (100 frames) on the deterministic clock. */
    bool saw_after_erase = false;
    for (int i = 0; i < 100; i++) {
        lxa_run_frames(1);
        output = GetOutput();
        if (output.find("READY: after erase") != std::string::npos) {
            saw_after_erase = true;
            break;
        }
    }

    ASSERT_TRUE(saw_after_erase) << output;

    lxa_flush_display();

    EXPECT_EQ(CountContentPixels(
                  window_info.x + 60,
                  window_info.y + 20,
                  window_info.x + 67,
                  window_info.y + 27,
                  0),
              0)
        << "Expected EraseImage to clear the image area";

    EXPECT_EQ(CountContentPixels(
                  window_info.x + 72,
                  window_info.y + 22,
                  window_info.x + 75,
                  window_info.y + 25,
                  0),
              0)
        << "Expected EraseImage to clear the chained image too (AmigaOS 3.1 reference)";

    EXPECT_TRUE(lxa_wait_exit(10000));

    output = GetOutput();
    EXPECT_NE(output.find("PASS: drawing_helpers all tests completed"), std::string::npos)
        << output;
}

/* Type WBENCHSCREEN windows open on the frontmost screen of that type, also
 * one of the program's own (DiskCat, AMICUS 15); checked on 1.3 and 3.1 */
TEST_F(IntuitionTest, WorkbenchTypeWindowScreen) {
    EXPECT_EQ(RunProgram("SYS:Tests/Intuition/WbWindow", "", 20000), 0);
    EXPECT_NE(GetOutput().find("PASS: wbwindow"), std::string::npos) << GetOutput();
}

class WindowRulesTest : public LxaUITest {
protected:
    void SetUp() override {
        config.rootless = false;
        LxaUITest::SetUp();
    }

    void CompareWithReference(const char *mode, const char *expected) {
        EXPECT_EQ(RunProgram("SYS:Tests/Intuition/WindowRules", mode, 60000), 0);
        EXPECT_EQ(GetOutput(), expected);
    }
};

TEST_F(WindowRulesTest, MoveStaysOnScreen) { CompareWithReference("m", kWindowRulesMove); }
TEST_F(WindowRulesTest, SizeLimits) { CompareWithReference("s", kWindowRulesSize); }
TEST_F(WindowRulesTest, UncoveredWindowsAreRepaired) { CompareWithReference("u", kWindowRulesUncover); }

/* InterChange Plus crashed on the first pointer move, which it had not asked
 * for, and left copies of its window behind when it was dragged.  The expected
 * behaviour is that of 1.3 and 3.1. */
class WindowDragTest : public LxaUITest, public ::testing::WithParamInterface<bool> {
protected:
    void SetUp() override {
        config.rootless = GetParam();
        LxaUITest::SetUp();
    }

    void Drag(int x0, int y0, int x1, int y1) {
        lxa_inject_drag_begin(x0, y0, LXA_MOUSE_LEFT);
        lxa_inject_drag_step((x0 + x1) / 2, (y0 + y1) / 2);
        lxa_inject_drag_end(x1, y1);
        RunFrames(20);
    }

    std::string Take() {
        std::string out = GetOutput();
        ClearOutput();
        return out;
    }
};

TEST_P(WindowDragTest, MouseMovesAndDragging) {
    lxa_window_info_t info;

    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/WindowRules", "i"), 0);
    ASSERT_TRUE(WaitForWindows(1, 5000));
    RunFrames(50);
    Take();

    lxa_inject_mouse(200, 125, 0, LXA_EVENT_MOUSEMOVE);
    RunFrames(10);
    lxa_inject_mouse(150, 115, 0, LXA_EVENT_MOUSEMOVE);
    RunFrames(10);
    EXPECT_EQ(Take(), "") << "moves without WFLG_REPORTMOUSE";

    Drag(150, 67, 160, 70);
    EXPECT_EQ(Take(), "class 20 code 0 iaddr plain at 50,27\n"
                      "class 40 code 0 iaddr plain at 60,30\n");
    Drag(310, 67, 320, 70);
    EXPECT_NE(Take().find("class 10 code 0 iaddr window at 215,28\n"), std::string::npos)
        << "moves while a GACT_FOLLOWMOUSE gadget is held";

    /* the pointer goes further than the window can */
    Drag(200, 45, 600, 200);
    std::string out = Take();
    EXPECT_EQ(out, "window now 340,156\n") << "one move, title bar drags are not reported";
    ASSERT_TRUE(GetWindowInfo(0, &info));
    EXPECT_EQ(info.x, 340);
    EXPECT_EQ(info.y, 156);

    Drag(400, 161, 20, 20);
    out = Take();
    EXPECT_EQ(out, "window now 0,15\n");

    lxa_inject_keypress(0x13, 0);   /* R: ReportMouse(TRUE) */
    RunFrames(20);
    Take();
    lxa_inject_mouse(150, 80, 0, LXA_EVENT_MOUSEMOVE);
    RunFrames(10);
    EXPECT_EQ(Take(), "class 10 code 0 iaddr window at 150,65\n");

    lxa_inject_keypress(0x10, 0);
    EXPECT_TRUE(lxa_wait_exit(10000));
}

INSTANTIATE_TEST_SUITE_P(HostModes, WindowDragTest, ::testing::Bool());

/* ScreenToBack()/ScreenToFront()/CloseScreen() change what is displayed
 * ("world", AMICUS: draws on a screen it sent to the back) */
TEST_F(IntuitionTest, FrontScreenIsDisplayed) {
    static const struct { const char *step; uint32_t color; } steps[] = {
        { "open", 0x0000ff }, { "back", 0xff0000 }, { "front", 0x0000ff }, { "close", 0xff0000 },
    };

    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/ScreenFront", ""), 0);
    for (const auto &s : steps) {
        uint8_t r = 0, g = 0, b = 0;
        for (int i = 0; i < 500 && GetOutput().find(s.step) == std::string::npos; i++)
            RunFrames(1);
        RunFrames(10);
        lxa_flush_display();
        ASSERT_TRUE(lxa_read_pixel_rgb(160, 100, &r, &g, &b)) << s.step;
        EXPECT_EQ(((uint32_t)r << 16) | (g << 8) | b, s.color) << s.step;
    }
    EXPECT_TRUE(lxa_wait_exit(10000));
}

/* Intuition's drawing keeps the window's RastPort state, and backdrop windows
 * do not get the clicks of the windows in front of them (InterChange) */
TEST_F(IntuitionTest, FrontWindowInputAndRastPort) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/FrontWin", ""), 0);
    for (const char *step : { "click 1", "click 2" }) {
        for (int i = 0; i < 500 && GetOutput().find(step) == std::string::npos; i++)
            RunFrames(1);
        RunFrames(10);
        lxa_inject_mouse_click(250, 105, LXA_MOUSE_LEFT);
        RunFrames(20);
    }
    EXPECT_TRUE(lxa_wait_exit(10000));
    EXPECT_NE(GetOutput().find("PASS: frontwin"), std::string::npos) << GetOutput();
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
