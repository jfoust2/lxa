/**
 * hostwindow_gtest.cpp - the host (SDL) windows of lxa
 *
 * The other drivers run headless.  These tests open real SDL windows on SDL's
 * dummy video driver and send events to them, in host pixels: the windows show
 * Amiga pixels in their shape and enlarged, and a click has to reach the Amiga
 * pixel under the pointer.
 */
#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "lxa_test.h"

using namespace lxa::testing;

class HostWindowTest : public LxaUITest, public ::testing::WithParamInterface<bool> {
protected:
    void SetUp() override {
        setenv("SDL_VIDEODRIVER", "dummy", 1);
        config.headless = false;
        config.rootless = GetParam();
        LxaUITest::SetUp();
    }

    static SDL_Window *HostWindow() {
        for (uint32_t id = 1; id < 100; id++)
            if (SDL_Window *w = SDL_GetWindowFromID(id))
                return w;
        return nullptr;
    }

    /* press and release the left button at a host window position */
    void HostClick(SDL_Window *w, int x, int y) {
        SDL_Event e;

        SDL_zero(e);
        e.type = SDL_MOUSEMOTION;
        e.motion.windowID = SDL_GetWindowID(w);
        e.motion.x = x;
        e.motion.y = y;
        SDL_PushEvent(&e);
        for (uint32_t type : { SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP }) {
            SDL_zero(e);
            e.type = type;
            e.button.windowID = SDL_GetWindowID(w);
            e.button.button = SDL_BUTTON_LEFT;
            e.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
            e.button.x = x;
            e.button.y = y;
            SDL_PushEvent(&e);
            RunFrames(5);
        }
    }

    std::string Take() {
        std::string out = GetOutput();
        ClearOutput();
        return out;
    }
};

TEST_P(HostWindowTest, ClicksReachTheAmigaPixel) {
    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/WindowRules", "i"), 0);
    ASSERT_TRUE(WaitForWindows(1, 5000));
    RunFrames(50);
    Take();

    SDL_Window *w = HostWindow();
    ASSERT_NE(w, nullptr);

    /* the window shows the Workbench screen (hires: pixels twice as high as
     * wide), or the window at 100,40 up to the screen's right edge with the
     * rows above it */
    int amiga_w = GetParam() ? 540 : 640, amiga_h = GetParam() ? 140 : 256;
    int left = GetParam() ? 100 : 0;
    int hw, hh;
    SDL_GetWindowSize(w, &hw, &hh);
    EXPECT_EQ(hw % amiga_w, 0) << hw << "x" << hh;
    EXPECT_EQ(hh, hw / amiga_w * 2 * amiga_h) << hw << "x" << hh;

    auto click = [&](int x, int y) {
        HostClick(w, (x - left) * hw / amiga_w, y * hh / amiga_h);
        return Take();
    };
    EXPECT_EQ(click(150, 67), "class 20 code 0 iaddr plain at 50,27\n"
                              "class 40 code 0 iaddr plain at 50,27\n");
    std::string out = click(310, 67);
    EXPECT_NE(out.find("iaddr follow at 210,27\n"), std::string::npos) << out;

    /* the user enlarges the window */
    SDL_SetWindowSize(w, hw * 3 / 2, hh * 3 / 2);
    hw = hw * 3 / 2;
    hh = hh * 3 / 2;
    RunFrames(5);
    EXPECT_EQ(click(160, 70), "class 20 code 0 iaddr plain at 60,30\n"
                              "class 40 code 0 iaddr plain at 60,30\n");

    /* Escape is a key of the Amiga, it does not end lxa */
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_KEYDOWN;
    e.key.windowID = SDL_GetWindowID(w);
    e.key.state = SDL_PRESSED;
    e.key.keysym.sym = SDLK_ESCAPE;
    SDL_PushEvent(&e);
    RunFrames(5);
    EXPECT_NE(Take().find("class 400 code 45 "), std::string::npos);
    EXPECT_TRUE(lxa_is_running());

    lxa_inject_keypress(0x10, 0);
    EXPECT_TRUE(lxa_wait_exit(10000));
}

/* The close button of a host window whose Amiga window has no close gadget:
 * the user is asked, "no" changes nothing, "yes" ends lxa.  (WindowRules'
 * window has no close gadget and does not ask for IDCMP_CLOSEWINDOW.) */
TEST_P(HostWindowTest, CloseButtonWithoutCloseGadget) {
    if (!GetParam())
        GTEST_SKIP() << "the Workbench screen's host window quits without asking";
    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/WindowRules", "i"), 0);
    ASSERT_TRUE(WaitForWindows(1, 5000));
    RunFrames(50);

    SDL_Window *w = HostWindow();
    ASSERT_NE(w, nullptr);
    auto close = [&](const char *answer) {
        SDL_Event e;
        setenv("LXA_CLOSE_CONFIRM", answer, 1);
        SDL_zero(e);
        e.type = SDL_WINDOWEVENT;
        e.window.windowID = SDL_GetWindowID(w);
        e.window.event = SDL_WINDOWEVENT_CLOSE;
        SDL_PushEvent(&e);
        RunFrames(5);
    };
    close("no");
    EXPECT_TRUE(lxa_is_running());
    close("yes");
    EXPECT_FALSE(lxa_is_running());
    unsetenv("LXA_CLOSE_CONFIRM");
}

/* The close button of the Workbench screen's host window ends lxa. */
TEST_P(HostWindowTest, CloseButtonOfTheWorkbenchScreen) {
    if (GetParam())
        GTEST_SKIP() << "rootless: no host window for the screen";
    ASSERT_EQ(lxa_load_program("SYS:Tests/Intuition/WindowRules", "i"), 0);
    ASSERT_TRUE(WaitForWindows(1, 5000));
    RunFrames(50);

    SDL_Window *w = HostWindow();
    ASSERT_NE(w, nullptr);
    SDL_Event e;
    SDL_zero(e);
    e.type = SDL_WINDOWEVENT;
    e.window.windowID = SDL_GetWindowID(w);
    e.window.event = SDL_WINDOWEVENT_CLOSE;
    SDL_PushEvent(&e);
    RunFrames(5);
    EXPECT_FALSE(lxa_is_running());
}

INSTANTIATE_TEST_SUITE_P(HostModes, HostWindowTest, ::testing::Bool());

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
