// `include <./a.scad>` inside a.scad, or the same file spelled through
// `x/../`, is the same file: included once, not a fresh one each time with
// a longer path (2026-12 security audit).
#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/utf8_path.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace fs = std::filesystem;
using namespace oscad;

namespace {

struct Dir {
    fs::path p = fs::temp_directory_path() / ("oscad_inc_" + std::to_string(std::random_device{}()));
    Dir() { fs::create_directories(p / "x"); }
    ~Dir() {
        std::error_code ec;
        fs::remove_all(p, ec);
    }
    std::string write(const std::string& name, const std::string& text) const {
        std::ofstream(p / name) << text;
        return utf8FromPath(p / name);
    }
};

// Two spellings of itself, so each level used to double the paths tried.
const char* kSelf = "include <./a.scad>\ninclude <x/../a.scad>\nx = 1;\n";

}  // namespace

TEST(IncludeCycle, ASelfIncludeSpelledTwoWaysIsIncludedOnce) {
    Dir d;
    const std::string a = d.write("a.scad", kSelf);
    const ParsedProgram prog = getProgramFromFile(a);
    EXPECT_EQ(prog.nodes.size(), 1u);  // x = 1, once
}

TEST(IncludeCycle, TheUncachedPathIncludesItOnceToo) {
    Dir d;
    const std::string a = d.write("a.scad", kSelf);
    EXPECT_EQ(getASTFromFile(a).size(), 1u);  // x = 1
}
