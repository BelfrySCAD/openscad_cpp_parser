// `function NAME`: a declared or builtin function as a value (BelfrySCAD
// #1190). `function (` starts a literal and `function NAME` a reference, so
// the two never conflict; like the literal, a reference is only ever the
// whole of `expr`.

#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/pretty_print.hpp"
#include "openscad_cpp_parser/serialization.hpp"
#include "test_helpers.hpp"

#include <gtest/gtest.h>

using namespace oscad;

namespace {

const FunctionReference* refOf(const std::vector<std::unique_ptr<ASTNode>>& ast) {
    auto* a = dynamic_cast<Assignment*>(ast[0].get());
    return a ? dynamic_cast<const FunctionReference*>(a->expr.get()) : nullptr;
}

} // namespace

TEST(FunctionReference, ParsesAName) {
    const auto ast = parseSrc("c = function cos;");
    const FunctionReference* r = refOf(ast);
    ASSERT_NE(r, nullptr);
    EXPECT_EQ(r->kind(), NodeKind::FunctionReference);
    EXPECT_EQ(r->name, "cos");
}

TEST(FunctionReference, SitsBesideTheLiteralAndTheDeclaration) {
    EXPECT_NO_THROW(parseSrc("function f(x) = x; g = function(x) x; h = function f;"));
    EXPECT_NO_THROW(parseSrc("fs = [function sin, function cos]; t = c ? function sin : function cos;"));
    EXPECT_NO_THROW(parseSrc("y = apply(function sq, 3);"));
}

TEST(FunctionReference, IsTheWholeOfAnExpressionLikeTheLiteral) {
    EXPECT_THROW(parseSrc("x = function cos == c;"), ParseError);
    EXPECT_THROW(parseSrc("x = function cos(60);"), ParseError);
    EXPECT_NO_THROW(parseSrc("x = (function cos) == c;"));
}

TEST(FunctionReference, ToStringRoundTrips) {
    const auto ast = parseSrc("c = function cos;");
    EXPECT_EQ(ast[0]->toString(), "c = function cos");
    EXPECT_NE(refOf(parseSrc(ast[0]->toString() + ";")), nullptr);
    // Parenthesized as an operand, as a literal is.
    EXPECT_EQ(parseSrc("x = (function cos) == c;")[0]->toString(), "x = (function cos) == c");
}

TEST(FunctionReference, JsonRoundTrips) {
    const auto back = astFromJsonString(astToJsonString(parseSrc("c = function cos;")));
    const FunctionReference* r = refOf(back);
    ASSERT_NE(r, nullptr);
    EXPECT_EQ(r->name, "cos");
}

TEST(FunctionReference, PrettyPrintReparses) {
    const std::string out = toOpenscad(parseSrc("c = function cos;"));
    EXPECT_NE(out.find("function cos"), std::string::npos) << out;
    EXPECT_NE(refOf(parseSrc(out)), nullptr) << out;
}
