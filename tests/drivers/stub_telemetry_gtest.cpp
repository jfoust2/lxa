/**
 * stub_telemetry_gtest.cpp - Phase 203: stub telemetry
 *
 * Every stub, partial implementation and empty LVO slot reports through
 * LXA_UNIMPLEMENTED.  These tests prove that
 *   - calls are recorded with library, function and hit count,
 *   - empty exec.library vectors are identified by LVO,
 *   - strict mode stops the run at the first call (exit code 125),
 *   - private/reserved slots no longer halt the emulator.
 */

#include "lxa_test.h"

#include <algorithm>
#include <cstring>
#include <strings.h>

using namespace lxa::testing;

static const lxa_unimplemented_t *FindEntry(const std::vector<lxa_unimplemented_t> &log,
                                            const char *lib, const char *fn)
{
    for (const auto &e : log)
        if (strcmp(e.lib, lib) == 0 && strcmp(e.function, fn) == 0)
            return &e;
    return nullptr;
}

static std::vector<lxa_unimplemented_t> GetLog()
{
    int n = lxa_get_unimplemented_log(nullptr, 0);
    std::vector<lxa_unimplemented_t> v(n > 0 ? n : 0);
    if (n > 0)
        lxa_get_unimplemented_log(v.data(), n);
    return v;
}

class StubTelemetryTest : public LxaTest {
};

TEST_F(StubTelemetryTest, CleanProgramRecordsNothing)
{
    ASSERT_EQ(RunProgram("SYS:Tests/Dos/HelloWorld", "", 5000), 0);
    EXPECT_EQ(lxa_get_unimplemented_log(nullptr, 0), 0);
}

TEST_F(StubTelemetryTest, StubAndEmptyVectorAreRecorded)
{
    ASSERT_EQ(RunProgram("SYS:Tests/Exec/StubProbe", "", 5000), 0) << GetOutput();
    std::string out = GetOutput();
    EXPECT_NE(out.find("stub_probe: done"), std::string::npos) << out;

    auto log = GetLog();
    const lxa_unimplemented_t *cx = FindEntry(log, "exec", "Debug");
    ASSERT_NE(cx, nullptr) << "Debug stub not recorded";
    EXPECT_EQ(cx->count, 1);
    EXPECT_EQ(strncmp(cx->detail, "stub:", 5), 0) << cx->detail;
    EXPECT_STREQ(cx->first_task, "exec bootstrap");

    const lxa_unimplemented_t *ev = FindEntry(log, "exec", "LVO -786");
    ASSERT_NE(ev, nullptr) << "empty exec vector (ObtainQuickVector) not recorded";
    EXPECT_EQ(ev->count, 1);
}

TEST_F(StubTelemetryTest, ClearResetsLog)
{
    ASSERT_EQ(RunProgram("SYS:Tests/Exec/StubProbe", "", 5000), 0);
    ASSERT_GT(lxa_get_unimplemented_log(nullptr, 0), 0);
    lxa_clear_unimplemented_log();
    EXPECT_EQ(lxa_get_unimplemented_log(nullptr, 0), 0);
}

class StrictUnimplementedTest : public LxaTest {
protected:
    StrictUnimplementedTest() { config.strict_unimplemented = true; }
};

TEST_F(StrictUnimplementedTest, StrictModeStopsAtFirstStub)
{
    int rc = RunProgram("SYS:Tests/Exec/StubProbe", "", 5000);
    std::string out = GetOutput();

    EXPECT_EQ(rc, LXA_EXIT_UNIMPLEMENTED) << out;
    EXPECT_NE(out.find("stub_probe: start"), std::string::npos) << out;
    EXPECT_EQ(out.find("after Debug"), std::string::npos)
        << "strict mode must stop before the stub returns\n" << out;
    EXPECT_FALSE(lxa_is_running());

    auto log = GetLog();
    ASSERT_EQ(log.size(), 1u);
    EXPECT_STREQ(log[0].function, "Debug");
}

TEST_F(StrictUnimplementedTest, StrictModeIgnoresCleanPrograms)
{
    EXPECT_EQ(RunProgram("SYS:Tests/Dos/HelloWorld", "", 5000), 0);
    EXPECT_NE(GetOutput().find("Hello"), std::string::npos);
}

/* ---- log of missing things (lxa_get_missing_log) ---- */

static std::vector<lxa_missing_t> GetMissing()
{
    int n = lxa_get_missing_log(nullptr, 0);
    std::vector<lxa_missing_t> v(n > 0 ? n : 0);
    if (n > 0)
        lxa_get_missing_log(v.data(), n);
    return v;
}

static const lxa_missing_t *FindMissing(const std::vector<lxa_missing_t> &log, int kind, const char *name)
{
    for (const auto &e : log)
        if (e.kind == kind && strcasecmp(e.name, name) == 0)
            return &e;
    return nullptr;
}

static std::string Dump(const std::vector<lxa_missing_t> &log)
{
    std::string s;
    for (const auto &e : log)
        s += std::string(e.text) + " [" + e.first_task + "]\n";
    return s;
}

class MissingLogTest : public LxaTest {
};

TEST_F(MissingLogTest, CleanProgramRecordsNothing)
{
    ASSERT_EQ(RunProgram("SYS:Tests/Dos/HelloWorld", "", 5000), 0);
    auto log = GetMissing();
    EXPECT_TRUE(log.empty()) << Dump(log);
}

TEST_F(MissingLogTest, EveryKindIsRecorded)
{
    ASSERT_EQ(RunProgram("SYS:Tests/Exec/MissingProbe", "", 5000), 0) << GetOutput();
    std::string out = GetOutput();
    ASSERT_NE(out.find("missing_probe: done"), std::string::npos) << out;
    auto log = GetMissing();
    std::string all = Dump(log);

    const lxa_missing_t *e = FindMissing(log, 1, "lxa_nosuch.library");
    ASSERT_NE(e, nullptr) << all;
    EXPECT_EQ(e->a, 3);
    EXPECT_EQ(e->count, 1);
    EXPECT_STREQ(e->first_task, "exec bootstrap") << all;

    e = FindMissing(log, 2, "exec.library");
    ASSERT_NE(e, nullptr) << all;
    EXPECT_EQ(e->a, 999);
    EXPECT_GT(e->b, 0);

    EXPECT_NE(FindMissing(log, 5, "lxa_nosuch.device"), nullptr) << all;

    e = FindMissing(log, 7, "lxa_nosuch.font");
    ASSERT_NE(e, nullptr) << all;
    EXPECT_EQ(e->a, 11);

    e = FindMissing(log, 8, "topaz.font");
    ASSERT_NE(e, nullptr) << all;
    EXPECT_EQ(e->a, 13);
    EXPECT_NE(e->b, 13);

    EXPECT_NE(FindMissing(log, 9, "LxaNoSuchVolume"), nullptr) << all;
    EXPECT_NE(std::string(log[0].text).find("not found"), std::string::npos) << all;

    /* the same records as JSON for the application's manifest */
    std::string path = ::testing::TempDir() + "lxa_missing_test.json";
    ASSERT_EQ(lxa_write_missing_json(path.c_str()), 0);
    FILE *f = fopen(path.c_str(), "r");
    ASSERT_NE(f, nullptr);
    std::string json;
    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        json.append(buf, n);
    fclose(f);
    remove(path.c_str());
    EXPECT_NE(json.find("\"schema\": \"lxa-missing/1\""), std::string::npos) << json;
    EXPECT_NE(json.find("{\"kind\": \"library\", \"name\": \"lxa_nosuch.library\", \"a\": 3,"),
              std::string::npos) << json;
    EXPECT_NE(json.find("{\"kind\": \"font-size\", \"name\": \"topaz.font\", \"a\": 13,"),
              std::string::npos) << json;
    EXPECT_NE(json.find("{\"kind\": \"volume\", \"name\": \"LxaNoSuchVolume\""), std::string::npos) << json;
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
