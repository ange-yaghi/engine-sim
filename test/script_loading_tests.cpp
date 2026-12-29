#include <gtest/gtest.h>

#include "../scripting/include/compiler.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>

namespace {
    class ScriptLoadingTests : public ::testing::Test {
    protected:
        void SetUp() override {
            // Tests may run in parallel
            m_directory =
                std::filesystem::path(::testing::TempDir())
                / ("engine sim scripts " + std::to_string(std::random_device()()));
            std::filesystem::create_directories(m_directory);
        }

        void TearDown() override {
            std::filesystem::remove_all(m_directory);
        }

        std::string asset(const std::string &path) const {
            return std::string(ATG_ENGINE_SIM_PROJECT_DIR) + "/assets/" + path;
        }

        std::string write(const std::string &source) const {
            const std::filesystem::path path = m_directory / "script.mr";
            std::ofstream(path) << source;
            return path.string();
        }

        bool load(const std::string &path) {
            m_error.clear();
            const bool loaded = es_script::Compiler::loadFile(path, &m_output, &m_error);
            EXPECT_EQ(loaded, m_output.engine != nullptr);
            EXPECT_EQ(loaded, m_error.empty()) << m_error;
            return loaded;
        }

        std::filesystem::path m_directory;
        es_script::Compiler::Output m_output;
        std::string m_error;
    };
}

TEST_F(ScriptLoadingTests, TopLevelStatements) {
    ASSERT_TRUE(load(asset("main.mr"))) << m_error;
    EXPECT_NE(m_output.vehicle, nullptr);
    EXPECT_NE(m_output.transmission, nullptr);
    EXPECT_TRUE(m_output.applicationSettingsSpecified);
}

TEST_F(ScriptLoadingTests, ImportsAssetsFromOtherDirectory) {
    const std::string path = write(
        "import \"engine_sim.mr\"\n"
        "import \"themes/default.mr\"\n"
        "import \"engines/kohler/kohler_ch750.mr\"\n"
        "use_default_theme()\n"
        "set_engine(kohler_ch750())\n");
    EXPECT_TRUE(load(path)) << m_error;
}

TEST_F(ScriptLoadingTests, FailureDoesNotReturnPreviousEngine) {
    ASSERT_TRUE(load(asset("main.mr"))) << m_error;

    EXPECT_FALSE(load(write("import \"engine_sim.mr\"\n")));
    EXPECT_FALSE(load(write("import \"engine_sim.mr\"\nset_engine(undefined())\n")));
    EXPECT_FALSE(load(write("this is not a script {{{")));
    EXPECT_FALSE(load(write("")));
    EXPECT_FALSE(load((m_directory / "missing.mr").string()));
}

namespace {
    std::vector<std::string> findBundledEngines() {
        namespace fs = std::filesystem;
        const fs::path root = fs::path(ATG_ENGINE_SIM_PROJECT_DIR) / "assets/engines";

        std::vector<std::string> paths;
        for (const auto &entry : fs::recursive_directory_iterator(root)) {
            // radial.mr only defines parts that are shared by the radial engines
            if (entry.path().extension() == ".mr" && entry.path().filename() != "radial.mr") {
                paths.push_back(entry.path().lexically_relative(root).generic_string());
            }
        }

        std::sort(paths.begin(), paths.end());
        return paths;
    }

    class BundledEngineTests
        : public ScriptLoadingTests
        , public ::testing::WithParamInterface<std::string> { /* void */ };
}

TEST_P(BundledEngineTests, Loads) {
    EXPECT_TRUE(load(asset("engines/" + GetParam()))) << m_error;
    EXPECT_FALSE(m_output.applicationSettingsSpecified);
}

INSTANTIATE_TEST_SUITE_P(
    Engines,
    BundledEngineTests,
    ::testing::ValuesIn(findBundledEngines()),
    [](const auto &info) {
        std::string name = info.param;
        std::replace_if(
            name.begin(), name.end(), [](char c) { return !std::isalnum(c); }, '_');
        return name;
    });

TEST_F(ScriptLoadingTests, PartsWithoutEngine) {
    EXPECT_FALSE(load(asset("engines/atg-video-2/radial.mr")));
}
