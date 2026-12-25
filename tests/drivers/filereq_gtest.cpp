/**
 * filereq_gtest.cpp - Google Test version of FileReq test
 *
 * Tests the FileReq sample which demonstrates ASL file requesters.
 */

#include "lxa_test.h"

using namespace lxa::testing;

class FileReqTest : public LxaUITest {
protected:
    void SetUp() override {
        LxaUITest::SetUp();
        
        // Load the FileReq program
        ASSERT_EQ(lxa_load_program("SYS:FileReq", ""), 0) 
            << "Failed to load FileReq";
        
        // Wait for file requester window to open
        ASSERT_TRUE(WaitForWindows(1, 5000)) 
            << "File requester did not open within 5 seconds";
        
        // Get window information
        ASSERT_TRUE(GetWindowInfo(0, &window_info)) 
            << "Could not get window info";
        
        // Let task process
        WaitForEventLoop(100, 10000);
    }
};

TEST_F(FileReqTest, RequesterOpens) {
    EXPECT_GE(window_info.width, 200) << "File requester should have reasonable width";
    EXPECT_GE(window_info.height, 100) << "File requester should have reasonable height";
}

TEST_F(FileReqTest, WindowPositionAndSize) {
    // FileReq sample sets LeftEdge=0, TopEdge=0, Width=320, Height=400
    // After fix: LeftEdge=0 accepted (was defaulting to 50 due to > 0 check)
    //            TopEdge=0 accepted (was defaulting to 30 due to > 0 check)
    //            Height clamped from 400 to 256 (screen height)
    //            Width=320 fits within 640, so unchanged
    EXPECT_EQ(window_info.x, 0) << "LeftEdge=0 should be honored, not defaulted to 50";
    EXPECT_EQ(window_info.y, 0) << "TopEdge=0 should be honored, not defaulted to 30";
    EXPECT_LE(window_info.y + window_info.height, 256) 
        << "Window bottom should not extend below screen (256 lines)";
    EXPECT_EQ(window_info.width, 320) << "Width=320 should be preserved";
}

/* the requester's gadget IDs are 3.1's (probe asl/filereqlayout) */
enum { FR_OK = 1, FR_CANCEL = 2, FR_FILE = 10 };

static int GadgetWithId(const std::vector<lxa_gadget_info_t> &gadgets, int id)
{
    for (size_t i = 0; i < gadgets.size(); i++)
        if (gadgets[i].gadget_id == id && !(gadgets[i].gadget_type & 0xf000))
            return (int)i;
    return -1;
}

TEST_F(FileReqTest, CancelButton) {
    int cancel = GadgetWithId(GetGadgets(), FR_CANCEL);
    ASSERT_GE(cancel, 0);

    ClearOutput();
    ASSERT_TRUE(ClickGadget(cancel));
    EXPECT_TRUE(lxa_wait_exit(5000)) << "Program should exit after Cancel button";
    EXPECT_EQ(GetOutput().find("PATH="), std::string::npos) << GetOutput();
}

TEST_F(FileReqTest, OKReturnsDrawerAndFile) {
    int ok = GadgetWithId(GetGadgets(), FR_OK);
    ASSERT_GE(ok, 0);

    ClearOutput();
    RunFrames(50);              /* the requester activates its File gadget */
    TypeString("2");            /* the cursor is before the given name */
    RunFrames(10);
    ASSERT_TRUE(ClickGadget(ok));
    EXPECT_TRUE(lxa_wait_exit(5000)) << "Program should exit after OK button";

    std::string output = GetOutput();
    EXPECT_NE(output.find("PATH=libs:  FILE=2asl.library"), std::string::npos) << output;
    /* 3.1 fills in fr_ArgList only with ASLFR_DoMultiSelect (asl/filereq) */
    EXPECT_NE(output.find("NUMARGS=0"), std::string::npos) << output;
}

/* A requester opened without a drawer lists the current directory, as on
 * 3.1 (Fred Fish MuchMore showed an empty list).  FileReqCwd starts in its
 * own drawer, the samples, so the list has many entries. */
class FileReqCwdTest : public LxaUITest {
protected:
    std::vector<std::string> text_log_;

    void TearDown() override {
        lxa_clear_text_hook();
        LxaUITest::TearDown();
    }
};

TEST_F(FileReqCwdTest, EmptyDrawerListsCurrentDirectory) {
    lxa_set_text_hook([](const char *s, int n, int, int, void *ud) {
        ((std::vector<std::string>*)ud)->push_back(std::string(s, n));
    }, &text_log_);
    ASSERT_EQ(lxa_load_program("SYS:FileReqCwd", ""), 0);
    ASSERT_TRUE(WaitForWindows(1, 5000)) << "File requester did not open";
    WaitForEventLoop(100, 10000);

    /* everything drawn besides the requester's own labels is a list entry;
     * the list is drawn entry by entry, so wait (in emulated frames) */
    static const char *labels[] = { "Select File", "Drawer:", "File:", "OK", "Cancel",
                                    "Workbench Screen" };
    auto count_entries = [&]() {
        int entries = 0;
        for (const auto &s : text_log_) {
            bool label = s.find_first_not_of(' ') == std::string::npos;
            for (const char *l : labels)
                label = label || s == l;
            entries += !label;
        }
        return entries;
    };
    for (int f = 0; f < 250 && count_entries() < 3; f += 5)
        RunFrames(5);
    std::string all;
    for (const auto &s : text_log_)
        all += "[" + s + "] ";
    EXPECT_GE(count_entries(), 3) << all;
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
