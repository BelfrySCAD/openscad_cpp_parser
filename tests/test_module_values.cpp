// `module NAME` and `module(...) { ... }`: modules as values (BelfrySCAD
// #1190). Like their function counterparts, both are only ever the whole of
// `expr`.

#include "openscad_cpp_parser/api.hpp"
#include "openscad_cpp_parser/pretty_print.hpp"
#include "openscad_cpp_parser/serialization.hpp"
#include "test_helpers.hpp"

#include <gtest/gtest.h>

using namespace oscad;

namespace {

template <typename T>
const T* rhsOf(const std::vector<std::unique_ptr<ASTNode>>& ast) {
    auto* a = dynamic_cast<Assignment*>(ast[0].get());
    return a ? dynamic_cast<const T*>(a->expr.get()) : nullptr;
}

} // namespace

TEST(ModuleReference, ParsesAName) {
    const auto ast = parseSrc("m = module cube;");
    const auto* r = rhsOf<ModuleReference>(ast);
    ASSERT_NE(r, nullptr);
    EXPECT_EQ(r->name, "cube");
}

TEST(ModuleReference, SitsBesideTheDeclaration) {
    EXPECT_NO_THROW(parseSrc("module foo() cube(1); m = module foo; apply(module foo) sphere(1);"));
    EXPECT_NO_THROW(parseSrc("ms = [module cube, module sphere]; t = c ? module cube : module sphere;"));
}

TEST(ModuleReference, IsTheWholeOfAnExpression) {
    EXPECT_THROW(parseSrc("x = module cube == m;"), ParseError);
    EXPECT_NO_THROW(parseSrc("x = (module cube) == m;"));
}

TEST(ModuleReference, RoundTrips) {
    const auto ast = parseSrc("m = module cube;");
    EXPECT_EQ(ast[0]->toString(), "m = module cube");
    EXPECT_NE(rhsOf<ModuleReference>(astFromJsonString(astToJsonString(ast))), nullptr);
    EXPECT_NE(rhsOf<ModuleReference>(parseSrc(toOpenscad(ast))), nullptr);
}

TEST(ModuleLiteral, ParsesParametersAndABody) {
    const auto ast = parseSrc("m = module(x, y = 2) { cube(x); translate([y, 0, 0]) children(); };");
    const auto* l = rhsOf<ModuleLiteral>(ast);
    ASSERT_NE(l, nullptr);
    ASSERT_EQ(l->decl->parameters.size(), 2u);
    EXPECT_EQ(l->decl->parameters[1]->name->name, "y");
    EXPECT_EQ(l->decl->children.size(), 2u);
}

TEST(ModuleLiteral, NeedsBraces) {
    EXPECT_THROW(parseSrc("m = module(x) cube(x);"), ParseError);
    EXPECT_NO_THROW(parseSrc("m = module() {};"));
    EXPECT_NO_THROW(parseSrc("apply(module(s) { cube(s); }, 3);"));
}

TEST(ModuleLiteral, IsNotHoistedAsAModule) {
    // Its nameless declaration must not land in any scope.
    auto ast = parseSrc("m = module() { cube(1); };");
    auto scope = buildScopes(ast);
    EXPECT_EQ(scope->lookupModule(""), nullptr);
}

TEST(ModuleLiteral, BodySeesItsParametersAndTheEnclosingScope) {
    auto ast = parseSrc("k = 1; m = module(x) { y = x + k; cube(y); };");
    auto scope = buildScopes(ast);
    const auto* l = dynamic_cast<const ModuleLiteral*>(static_cast<Assignment&>(*ast[1]).expr.get());
    ASSERT_NE(l, nullptr);
    const Scope* s = scopeOf(*scope, *l->decl->children[1]);
    ASSERT_NE(s, nullptr);
    EXPECT_NE(s->lookupVariable("x"), nullptr);
    EXPECT_NE(s->lookupVariable("y"), nullptr);
    EXPECT_NE(s->lookupVariable("k"), nullptr);
}

TEST(ModuleLiteral, RoundTrips) {
    const auto ast = parseSrc("m = module(x) { cube(x); sphere(x); };");
    const std::string s = ast[0]->toString();
    EXPECT_EQ(s, "m = module(x) { cube(x); sphere(x); }");
    EXPECT_NE(rhsOf<ModuleLiteral>(parseSrc(s + ";")), nullptr) << s;
    const auto back = astFromJsonString(astToJsonString(ast));
    const auto* l = rhsOf<ModuleLiteral>(back);
    ASSERT_NE(l, nullptr);
    EXPECT_EQ(l->decl->children.size(), 2u);
    const std::string out = toOpenscad(ast);
    const auto reparsed = parseSrc(out);
    const auto* p = rhsOf<ModuleLiteral>(reparsed);
    ASSERT_NE(p, nullptr) << out;
    EXPECT_EQ(p->decl->children.size(), 2u) << out;
}

// `lib.mod.shape(10);`: a module call on a member (#1190). `name` is the
// member key and `receiver` the object it is read from.

TEST(MemberModularCall, ParsesADottedChain) {
    const auto ast = parseSrc("lib.mod.shape(10) cube(1);");
    const auto* c = dynamic_cast<const ModularCall*>(ast[0].get());
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->name->name, "shape");
    ASSERT_EQ(c->arguments.size(), 1u);
    EXPECT_EQ(c->children.size(), 1u);
    const auto* m = dynamic_cast<const PrimaryMember*>(c->receiver.get());
    ASSERT_NE(m, nullptr);
    EXPECT_EQ(m->member->name, "mod");
    const auto* root = dynamic_cast<const Identifier*>(m->left.get());
    ASSERT_NE(root, nullptr);
    EXPECT_EQ(root->name, "lib");
}

TEST(MemberModularCall, OneDot) {
    const auto ast = parseSrc("o.draw();");
    const auto* c = dynamic_cast<const ModularCall*>(ast[0].get());
    ASSERT_NE(c, nullptr);
    EXPECT_EQ(c->name->name, "draw");
    EXPECT_NE(dynamic_cast<const Identifier*>(c->receiver.get()), nullptr);
}

TEST(MemberModularCall, PlainCallHasNoReceiver) {
    const auto ast = parseSrc("cube(1);");
    EXPECT_EQ(static_cast<const ModularCall&>(*ast[0]).receiver, nullptr);
}

TEST(MemberModularCall, NamesOnly) {
    EXPECT_THROW(parseSrc("f().g();"), ParseError);
    EXPECT_THROW(parseSrc("a[0].g();"), ParseError);
    EXPECT_NO_THROW(parseSrc("module m() { a.b.c(); } if (x) o.p(); else o.q(); for (i = [1:2]) lib.box(i); #o.p();"));
}

TEST(MemberModularCall, AssignmentsStillParse) {
    EXPECT_NO_THROW(parseSrc("x = lib.val.UP; y = lib.fn.f(1); lib.mod.box(1);"));
}

TEST(MemberModularCall, RoundTrips) {
    const auto ast = parseSrc("lib.mod.shape(10) cube(1);");
    EXPECT_EQ(ast[0]->toString(), "lib.mod.shape(10) cube(1)");
    for (const auto& back : {astFromJsonString(astToJsonString(ast)), parseSrc(toOpenscad(ast))}) {
        const auto* c = dynamic_cast<const ModularCall*>(back[0].get());
        ASSERT_NE(c, nullptr);
        EXPECT_EQ(c->name->name, "shape");
        EXPECT_NE(dynamic_cast<const PrimaryMember*>(c->receiver.get()), nullptr);
    }
    EXPECT_EQ(toOpenscad(ast), toOpenscad(parseSrc(toOpenscad(ast))));
}
