#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/utf8_path.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#if !defined(_WIN32)
#include <sys/stat.h>
#endif

namespace fs = std::filesystem;
using namespace oscad;

namespace {

#if defined(_WIN32)
constexpr const char* kHomeVar = "USERPROFILE";
void setEnv(const char* k, const std::string& v) { _putenv_s(k, v.c_str()); }
#else
constexpr const char* kHomeVar = "HOME";
void setEnv(const char* k, const std::string& v) { setenv(k, v.c_str(), 1); }
#endif

// A scratch home holding a private key and an ordinary library, with the
// home variable pointed at it for the test's duration.
struct ScratchHome {
    fs::path dir = fs::temp_directory_path() / "oscad_read_policy";
    std::optional<std::string> saved = getenvUtf8(kHomeVar);
    ScratchHome() {
        fs::remove_all(dir);
        fs::create_directories(dir / ".ssh");
        fs::create_directories(dir / "lib");
        std::ofstream(dir / ".ssh" / "id_rsa.scad") << "x = 1;\n";
        std::ofstream(dir / "lib" / "ok.scad") << "y = 2;\n";
        setEnv(kHomeVar, utf8FromPath(dir));
    }
    ~ScratchHome() {
        setEnv(kHomeVar, saved.value_or(""));
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    std::string at(const char* rel) const { return utf8FromPath(dir / pathFromUtf8(rel)); }
};

} // namespace

TEST(ReadPolicy, RefusesKeysButNotOrdinaryFiles) {
    ScratchHome home;
    EXPECT_NE(scriptReadRefusal(home.at(".ssh/id_rsa.scad")).find("protected location"), std::string::npos);
    EXPECT_EQ(scriptReadRefusal(home.at("lib/ok.scad")), "");
    EXPECT_EQ(scriptReadRefusal(home.at("lib/missing.scad")), "");   // its read reports it
    EXPECT_EQ(scriptReadRefusal(home.at("lib")), "");   // its read fails by itself
    // `..` cannot step around it.
    EXPECT_NE(scriptReadRefusal(home.at("lib/../.ssh/id_rsa.scad")), "");
}

TEST(ReadPolicy, IncludeOfAProtectedFileIsAnError) {
    ScratchHome home;
    const std::string main = home.at("lib/main.scad");
    std::ofstream(pathFromUtf8(main)) << "include <" << utf8GenericFromPath(pathFromUtf8(home.at(".ssh/id_rsa.scad")))
                                      << ">\n";
    try {
        getASTFromFile(main, false, true);
        FAIL() << "expected an error";
    } catch (const std::runtime_error& e) {
        EXPECT_NE(std::string(e.what()).find("Refusing to read"), std::string::npos) << e.what();
    }
}

#if !defined(_WIN32)
TEST(ReadPolicy, ASymlinkIsJudgedByWhereItLeads) {
    ScratchHome home;
    fs::create_symlink(home.dir / ".ssh" / "id_rsa.scad", home.dir / "lib" / "innocent.scad");
    EXPECT_NE(scriptReadRefusal(home.at("lib/innocent.scad")), "");
    EXPECT_NE(scriptReadRefusal("/etc/hosts"), "");
    ASSERT_EQ(mkfifo(home.at("lib/pipe.scad").c_str(), 0600), 0);
    EXPECT_EQ(scriptReadRefusal(home.at("lib/pipe.scad")), "it is not a regular file");
}
#endif
