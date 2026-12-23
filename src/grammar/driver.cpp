#include "driver.hpp"

namespace oscad {

namespace {
template <typename Derived>
std::vector<std::unique_ptr<Derived>> nodeListCast(NodeList list) {
    std::vector<std::unique_ptr<Derived>> result;
    result.reserve(list.size());
    for (auto& n : list) {
        result.push_back(nodeCast<Derived>(std::move(n)));
    }
    return result;
}
} // namespace

void ParserDriver::reportError(const OscadLocation& loc, const std::string& message) {
    if (hadError) {
        return; // keep only the first error
    }
    hadError = true;
    errorLine = loc.first_line;
    errorColumn = loc.first_column;
    errorOffset = loc.first_offset;
    errorReason = message;
}

std::unique_ptr<Identifier> makeIdentifier(ParserDriver& driver, const OscadLocation& loc, std::string name) {
    const uint32_t under = driver.below();
    return driver.nest<Identifier>(std::make_unique<Identifier>(driver.toPosition(loc), std::move(name)),
                                under, loc);
}

NodePtr makeStringLiteral(ParserDriver& driver, const OscadLocation& loc, std::string val) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<StringLiteral>(driver.toPosition(loc), std::move(val)),
                                under, loc);
}

NodePtr makeNumberLiteral(ParserDriver& driver, const OscadLocation& loc, double val) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<NumberLiteral>(driver.toPosition(loc), val),
                                under, loc);
}

NodePtr makeBooleanLiteral(ParserDriver& driver, const OscadLocation& loc, bool val) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<BooleanLiteral>(driver.toPosition(loc), val),
                                under, loc);
}

NodePtr makeUndefinedLiteral(ParserDriver& driver, const OscadLocation& loc) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<UndefinedLiteral>(driver.toPosition(loc)),
                                under, loc);
}

NodePtr makeRangeLiteral(ParserDriver& driver, const OscadLocation& loc, NodePtr start, NodePtr end, NodePtr step) {
    const uint32_t under = driver.below(start, end, step);
    const bool implicitStep = !step;
    if (implicitStep) {
        step = std::make_unique<NumberLiteral>(driver.toPosition(loc), 1.0);
    }
    return driver.nest<ASTNode>(std::make_unique<RangeLiteral>(driver.toPosition(loc), nodeCast<Expression>(std::move(start)),
                                           nodeCast<Expression>(std::move(end)), nodeCast<Expression>(std::move(step)),
                                           implicitStep),
                                under, loc);
}

NodePtr makePositionalArgument(ParserDriver& driver, const OscadLocation& loc, NodePtr expr) {
    const uint32_t under = driver.below(expr);
    return driver.nest<ASTNode>(std::make_unique<PositionalArgument>(driver.toPosition(loc), nodeCast<Expression>(std::move(expr))),
                                under, loc);
}

NodePtr makeNamedArgument(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc, std::string name,
                           NodePtr expr) {
    const uint32_t under = driver.below(expr);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    return driver.nest<ASTNode>(std::make_unique<NamedArgument>(driver.toPosition(loc), std::move(nameNode), nodeCast<Expression>(std::move(expr))),
                                under, loc);
}

NodePtr makeParameterDeclaration(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc,
                                  std::string name, NodePtr defaultValue) {
    const uint32_t under = driver.below(defaultValue);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    std::unique_ptr<Expression> def = defaultValue ? nodeCast<Expression>(std::move(defaultValue)) : nullptr;
    return driver.nest<ASTNode>(std::make_unique<ParameterDeclaration>(driver.toPosition(loc), std::move(nameNode), std::move(def)),
                                under, loc);
}

NodePtr makeAssignment(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc, std::string name,
                        NodePtr expr) {
    const uint32_t under = driver.below(expr);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    return driver.nest<ASTNode>(std::make_unique<Assignment>(driver.toPosition(loc), std::move(nameNode), nodeCast<Expression>(std::move(expr))),
                                under, loc);
}

NodePtr makeLetOp(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodePtr body) {
    const uint32_t under = driver.below(assignments, body);
    return driver.nest<ASTNode>(std::make_unique<LetOp>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)),
                                    nodeCast<Expression>(std::move(body))),
                                under, loc);
}

NodePtr makeEchoOp(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodePtr body) {
    const uint32_t under = driver.below(arguments, body);
    return driver.nest<ASTNode>(std::make_unique<EchoOp>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                     nodeCast<Expression>(std::move(body))),
                                under, loc);
}

NodePtr makeProfileTimeOp(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodePtr body) {
    const uint32_t under = driver.below(arguments, body);
    return driver.nest<ASTNode>(std::make_unique<ProfileTimeOp>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                            nodeCast<Expression>(std::move(body))),
                                under, loc);
}

NodePtr makeAssertOp(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodePtr body) {
    const uint32_t under = driver.below(arguments, body);
    return driver.nest<ASTNode>(std::make_unique<AssertOp>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                       nodeCast<Expression>(std::move(body))),
                                under, loc);
}

NodePtr makeFunctionReference(ParserDriver& driver, const OscadLocation& loc, std::string name) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<FunctionReference>(driver.toPosition(loc), std::move(name)),
                                under, loc);
}

NodePtr makeModuleReference(ParserDriver& driver, const OscadLocation& loc, std::string name) {
    const uint32_t under = driver.below();
    return driver.nest<ASTNode>(std::make_unique<ModuleReference>(driver.toPosition(loc), std::move(name)),
                                under, loc);
}

NodePtr makeModuleLiteral(ParserDriver& driver, const OscadLocation& loc, NodeList parameters, NodeList children) {
    const uint32_t under = driver.below(parameters, children);
    auto decl = std::make_unique<ModuleDeclaration>(driver.toPosition(loc), makeIdentifier(driver, loc, ""),
                                                    nodeListCast<ParameterDeclaration>(std::move(parameters)),
                                                    std::move(children));
    return driver.nest<ASTNode>(std::make_unique<ModuleLiteral>(driver.toPosition(loc), std::move(decl)),
                                under, loc);
}

NodePtr makeFunctionLiteral(ParserDriver& driver, const OscadLocation& loc, NodeList parameters, NodePtr body) {
    const uint32_t under = driver.below(parameters, body);
    return driver.nest<ASTNode>(std::make_unique<FunctionLiteral>(driver.toPosition(loc), nodeListCast<ParameterDeclaration>(std::move(parameters)),
                                              nodeCast<Expression>(std::move(body))),
                                under, loc);
}

NodePtr makeTernaryOp(ParserDriver& driver, const OscadLocation& loc, NodePtr condition, NodePtr trueExpr,
                       NodePtr falseExpr) {
    const uint32_t under = driver.below(condition, trueExpr, falseExpr);
    return driver.nest<ASTNode>(std::make_unique<TernaryOp>(driver.toPosition(loc), nodeCast<Expression>(std::move(condition)),
                                        nodeCast<Expression>(std::move(trueExpr)), nodeCast<Expression>(std::move(falseExpr))),
                                under, loc);
}

NodePtr makePrimaryCall(ParserDriver& driver, const OscadLocation& loc, NodePtr left, NodeList arguments) {
    const uint32_t under = driver.below(left, arguments);
    return driver.nest<ASTNode>(std::make_unique<PrimaryCall>(driver.toPosition(loc), nodeCast<Expression>(std::move(left)),
                                          nodeListCast<Argument>(std::move(arguments))),
                                under, loc);
}

NodePtr makePrimaryIndex(ParserDriver& driver, const OscadLocation& loc, NodePtr left, NodePtr index) {
    const uint32_t under = driver.below(left, index);
    return driver.nest<ASTNode>(std::make_unique<PrimaryIndex>(driver.toPosition(loc), nodeCast<Expression>(std::move(left)),
                                           nodeCast<Expression>(std::move(index))),
                                under, loc);
}

NodePtr makePrimaryMember(ParserDriver& driver, const OscadLocation& loc, NodePtr left, const OscadLocation& memberLoc,
                           std::string member) {
    const uint32_t under = driver.below(left);
    auto memberNode = makeIdentifier(driver, memberLoc, std::move(member));
    return driver.nest<ASTNode>(std::make_unique<PrimaryMember>(driver.toPosition(loc), nodeCast<Expression>(std::move(left)), std::move(memberNode)),
                                under, loc);
}

NodePtr makeListCompLet(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodePtr body) {
    const uint32_t under = driver.below(assignments, body);
    return driver.nest<ASTNode>(std::make_unique<ListCompLet>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)),
                                          std::move(body)),
                                under, loc);
}

NodePtr makeListCompEach(ParserDriver& driver, const OscadLocation& loc, NodePtr body) {
    const uint32_t under = driver.below(body);
    return driver.nest<ASTNode>(std::make_unique<ListCompEach>(driver.toPosition(loc), std::move(body)),
                                under, loc);
}

NodePtr makeListCompFor(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodePtr body) {
    const uint32_t under = driver.below(assignments, body);
    return driver.nest<ASTNode>(std::make_unique<ListCompFor>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)),
                                          std::move(body)),
                                under, loc);
}

NodePtr makeListCompCFor(ParserDriver& driver, const OscadLocation& loc, NodeList inits, NodePtr condition, NodeList incrs,
                          NodePtr body) {
    const uint32_t under = driver.below(inits, condition, incrs, body);
    return driver.nest<ASTNode>(std::make_unique<ListCompCFor>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(inits)),
                                           nodeCast<Expression>(std::move(condition)), nodeListCast<Assignment>(std::move(incrs)),
                                           std::move(body)),
                                under, loc);
}

NodePtr makeListCompIf(ParserDriver& driver, const OscadLocation& loc, NodePtr condition, NodePtr trueExpr) {
    const uint32_t under = driver.below(condition, trueExpr);
    return driver.nest<ASTNode>(std::make_unique<ListCompIf>(driver.toPosition(loc), nodeCast<Expression>(std::move(condition)), std::move(trueExpr)),
                                under, loc);
}

NodePtr makeListCompIfElse(ParserDriver& driver, const OscadLocation& loc, NodePtr condition, NodePtr trueExpr,
                            NodePtr falseExpr) {
    const uint32_t under = driver.below(condition, trueExpr, falseExpr);
    return driver.nest<ASTNode>(std::make_unique<ListCompIfElse>(driver.toPosition(loc), nodeCast<Expression>(std::move(condition)),
                                             std::move(trueExpr), std::move(falseExpr)),
                                under, loc);
}

NodePtr makeListComprehension(ParserDriver& driver, const OscadLocation& loc, NodeList elements) {
    const uint32_t under = driver.below(elements);
    return driver.nest<ASTNode>(std::make_unique<ListComprehension>(driver.toPosition(loc), std::move(elements)),
                                under, loc);
}

NodePtr makeRenderExpression(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodeList children) {
    const uint32_t under = driver.below(arguments, children);
    return driver.nest<ASTNode>(std::make_unique<RenderExpression>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                              std::move(children)),
                                under, loc);
}

NodePtr makeModularCall(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc, std::string name,
                         NodeList arguments, NodeList children) {
    const uint32_t under = driver.below(arguments, children);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    return driver.nest<ASTNode>(std::make_unique<ModularCall>(driver.toPosition(loc), std::move(nameNode), nodeListCast<Argument>(std::move(arguments)),
                                         std::move(children)),
                                under, loc);
}

NodePtr makeMemberModularCall(ParserDriver& driver, const OscadLocation& loc, NodePtr receiver,
                              const OscadLocation& nameLoc, std::string name, NodeList arguments, NodeList children) {
    const uint32_t under = driver.below(receiver, arguments, children);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    auto call = std::make_unique<ModularCall>(driver.toPosition(loc), std::move(nameNode),
                                              nodeListCast<Argument>(std::move(arguments)), std::move(children));
    call->receiver = nodeCast<Expression>(std::move(receiver));
    return driver.nest<ASTNode>(std::move(call), under, loc);
}

NodePtr makeModularFor(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodeList body) {
    const uint32_t under = driver.below(assignments, body);
    return driver.nest<ASTNode>(std::make_unique<ModularFor>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)), std::move(body)),
                                under, loc);
}

NodePtr makeModularIntersectionFor(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodeList body) {
    const uint32_t under = driver.below(assignments, body);
    return driver.nest<ASTNode>(std::make_unique<ModularIntersectionFor>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)),
                                                     std::move(body)),
                                under, loc);
}

NodePtr makeModularLet(ParserDriver& driver, const OscadLocation& loc, NodeList assignments, NodeList children) {
    const uint32_t under = driver.below(assignments, children);
    return driver.nest<ASTNode>(std::make_unique<ModularLet>(driver.toPosition(loc), nodeListCast<Assignment>(std::move(assignments)),
                                        std::move(children)),
                                under, loc);
}

NodePtr makeModularEcho(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodeList children) {
    const uint32_t under = driver.below(arguments, children);
    return driver.nest<ASTNode>(std::make_unique<ModularEcho>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                         std::move(children)),
                                under, loc);
}

NodePtr makeModularAssert(ParserDriver& driver, const OscadLocation& loc, NodeList arguments, NodeList children) {
    const uint32_t under = driver.below(arguments, children);
    return driver.nest<ASTNode>(std::make_unique<ModularAssert>(driver.toPosition(loc), nodeListCast<Argument>(std::move(arguments)),
                                           std::move(children)),
                                under, loc);
}

NodePtr makeModularIf(ParserDriver& driver, const OscadLocation& loc, NodePtr condition, NodeList trueBranch) {
    const uint32_t under = driver.below(condition, trueBranch);
    return driver.nest<ASTNode>(std::make_unique<ModularIf>(driver.toPosition(loc), nodeCast<Expression>(std::move(condition)), std::move(trueBranch)),
                                under, loc);
}

NodePtr makeModularIfElse(ParserDriver& driver, const OscadLocation& loc, NodePtr condition, NodeList trueBranch,
                           NodeList falseBranch) {
    const uint32_t under = driver.below(condition, trueBranch, falseBranch);
    return driver.nest<ASTNode>(std::make_unique<ModularIfElse>(driver.toPosition(loc), nodeCast<Expression>(std::move(condition)),
                                           std::move(trueBranch), std::move(falseBranch)),
                                under, loc);
}

NodePtr makeModuleDeclaration(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc, std::string name,
                               NodeList parameters, NodeList children) {
    const uint32_t under = driver.below(parameters, children);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    return driver.nest<ASTNode>(std::make_unique<ModuleDeclaration>(driver.toPosition(loc), std::move(nameNode),
                                               nodeListCast<ParameterDeclaration>(std::move(parameters)), std::move(children)),
                                under, loc);
}

NodePtr makeFunctionDeclaration(ParserDriver& driver, const OscadLocation& loc, const OscadLocation& nameLoc, std::string name,
                                 NodeList parameters, NodePtr expr) {
    const uint32_t under = driver.below(parameters, expr);
    auto nameNode = makeIdentifier(driver, nameLoc, std::move(name));
    return driver.nest<ASTNode>(std::make_unique<FunctionDeclaration>(driver.toPosition(loc), std::move(nameNode),
                                                 nodeListCast<ParameterDeclaration>(std::move(parameters)),
                                                 nodeCast<Expression>(std::move(expr))),
                                under, loc);
}

NodePtr makeUseStatement(ParserDriver& driver, const OscadLocation& loc, std::string path) {
    const uint32_t under = driver.below();
    auto pathNode = std::make_unique<StringLiteral>(driver.toPosition(loc), std::move(path));
    return driver.nest<ASTNode>(std::make_unique<UseStatement>(driver.toPosition(loc), std::move(pathNode)),
                                under, loc);
}

NodePtr makeIncludeStatement(ParserDriver& driver, const OscadLocation& loc, std::string path) {
    const uint32_t under = driver.below();
    auto pathNode = std::make_unique<StringLiteral>(driver.toPosition(loc), std::move(path));
    return driver.nest<ASTNode>(std::make_unique<IncludeStatement>(driver.toPosition(loc), std::move(pathNode)),
                                under, loc);
}

} // namespace oscad
