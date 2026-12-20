// A script nested past ParserDriver::kMaxNesting is a ParseError, not a stack
// overflow in whatever walks the tree next (destructors first of all).
#include <gtest/gtest.h>

#include "test_helpers.hpp"

namespace oscad {
namespace {

std::string sum(int n) {
    std::string s = "x = 1";
    for (int i = 1; i < n; ++i) s += "+1";
    return s + ";";
}

std::string nested(const std::string& open, const std::string& close, int n) {
    std::string s = "x = ";
    for (int i = 0; i < n; ++i) s += open;
    s += "1";
    for (int i = 0; i < n; ++i) s += close;
    return s + ";";
}

TEST(NestingLimit, DeepScriptsAreParseErrors) {
    for (const std::string& code : {sum(200000), nested("[", "]", 200000), nested("-", "", 200000),
                                    nested("f(", ")", 200000), nested("true?1:", "", 200000)}) {
        try {
            parseSrc(code);
            FAIL() << "parsed: " << code.substr(0, 20);
        } catch (const ParseError& e) {
            EXPECT_NE(std::string(e.what()).find("levels deep"), std::string::npos) << e.what();
        }
    }
}

TEST(NestingLimit, JustUnderTheLimitParses) {
    EXPECT_NO_THROW(parseSrc(sum(4000)));
    EXPECT_NO_THROW(parseSrc(nested("[", "]", 4000)));
}

} // namespace
} // namespace oscad
