// BelfrySCAD #1185: a script in a folder with a non-ASCII name was "not
// found" on Windows. Paths reach the parser as UTF-8, and std::filesystem
// and fstream read a narrow string in the ANSI code page there. Only the
// Windows runner can fail this; elsewhere narrow strings are UTF-8 already.
#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/utf8_path.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
using namespace oscad;

namespace {

// Written with UCNs, so the folder is named right whatever encoding the
// compiler reads this source in. "тест ü" -- Cyrillic, and a Latin-1 letter.
const std::u8string kDirName = u8"тест ü";

struct NonAsciiDir {
    fs::path dir = fs::temp_directory_path() / kDirName;
    NonAsciiDir() {
        fs::create_directories(dir);
        std::ofstream(dir / "main.scad") << "include <inc.scad>\nx = y;\n";
        std::ofstream(dir / "inc.scad") << "y = 1;\n";
    }
    ~NonAsciiDir() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
    std::string utf8(const char* name) const { return utf8FromPath(dir / name); }
};

} // namespace

TEST(Utf8Paths, ConvertRoundTrips) {
    const std::string s = utf8FromPath(fs::path(kDirName));
    EXPECT_EQ(s, std::string(kDirName.begin(), kDirName.end()));
    EXPECT_EQ(pathFromUtf8(s), fs::path(kDirName));
}

TEST(Utf8Paths, AFileInANonAsciiFolderParsesWithItsIncludes) {
    NonAsciiDir d;
    auto ast = getASTFromFile(d.utf8("main.scad"));
    EXPECT_EQ(ast.size(), 2u);   // the include's `y = 1;`, then `x = y;`

    ParsedProgram prog = getProgramFromFile(d.utf8("main.scad"));
    EXPECT_EQ(prog.nodes.size(), 2u);

    auto found = findLibraryFile(d.utf8("main.scad"), "inc.scad");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(pathFromUtf8(*found), d.dir / "inc.scad");
}
