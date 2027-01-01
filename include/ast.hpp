#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "tokens.hpp"

struct Node;
using NodePtr = std::shared_ptr<Node>;
using Children = std::vector<std::pair<std::string, NodePtr>>;

struct Node
{
    virtual ~Node() = default;
    virtual std::string label() const = 0;
    virtual Children children() const { return {}; }
};

struct NumberNode : Node
{
    Token tok;
    explicit NumberNode(Token t) : tok(std::move(t)) {}
    std::string getValue() const { return tok.value; }
    std::string label() const override { return "Number " + tok.value; }
};

struct IdentifierNode : Node
{
    Token tok;
    explicit IdentifierNode(Token t) : tok(std::move(t)) {}
    std::string getValue() const { return tok.value; }
    std::string label() const override { return "Identifier " + tok.value; }
};

struct StringNode : Node
{
    Token tok;
    explicit StringNode(Token t) : tok(std::move(t)) {}
    std::string label() const override { return "String " + tok.value; }
};

struct BinOpNode : Node
{
    NodePtr left;
    Token op_tok;
    NodePtr right;
    std::string label() const override { return "BinaryOp " + op_tok.value; }
    Children children() const override { return {{"Left", left}, {"Right", right}}; }
};

// A sequence is stored in source order, including empty programs and blocks.
struct Statement : Node
{
    std::vector<NodePtr> items;
    bool is_program{false};
    std::string label() const override { return is_program ? "Program" : "Block"; }
    Children children() const override
    {
        Children result;
        for (const auto &item : items) result.emplace_back("", item);
        return result;
    }
};

struct Condition : Node
{
    NodePtr left;
    Token comparison;
    NodePtr right;
    std::string label() const override { return "Comparison " + comparison.value; }
    Children children() const override { return {{"Left", left}, {"Right", right}}; }
};

struct IfStatement : Node
{
    std::shared_ptr<Condition> condition;
    NodePtr then_body;
    NodePtr else_body;
    std::string label() const override { return "If"; }
    Children children() const override
    {
        Children result{{"Condition", condition}, {"Then", then_body}};
        if (else_body) result.emplace_back("Else", else_body);
        return result;
    }
};

struct WhileStatement : Node
{
    std::shared_ptr<Condition> condition;
    NodePtr body;
    std::string label() const override { return "While"; }
    Children children() const override { return {{"Condition", condition}, {"Body", body}}; }
};

struct PrintStatement : Node
{
    std::vector<NodePtr> arguments;
    std::string label() const override { return "Print"; }
    Children children() const override
    {
        Children result;
        for (const auto &arg : arguments) result.emplace_back("Argument", arg);
        return result;
    }
};

struct Assignment : Node
{
    Token identifier;
    NodePtr expression;
    std::string label() const override { return "Assignment " + identifier.value; }
    Children children() const override { return {{"Value", expression}}; }
};

struct Declaration : Node
{
    Token declaration_type;
    std::vector<Token> identifiers;
    NodePtr initializer; // Only an int declaration with one name may have an initializer.
    std::string label() const override { return "Declaration " + declaration_type.value; }
    Children children() const override
    {
        Children result;
        for (const auto &id : identifiers)
            result.emplace_back("", std::make_shared<IdentifierNode>(id));
        if (initializer) result.emplace_back("Initializer", initializer);
        return result;
    }
};

struct ForStatement : Node
{
    NodePtr initialization;
    std::shared_ptr<Condition> condition;
    NodePtr update;
    NodePtr body;
    std::string label() const override { return "For"; }
    Children children() const override
    {
        return {{"Initialization", initialization}, {"Condition", condition},
                {"Update", update}, {"Body", body}};
    }
};

struct BreakStatement : Node
{
    std::string label() const override { return "Break"; }
};

struct CaseStatement : Node
{
    Token keyword;
    Token value; // Only used by case, not by default.
    std::shared_ptr<Statement> body;
    std::string label() const override
    {
        return keyword.type == TokenType::Default ? "Default" : "Case " + value.value;
    }
    Children children() const override { return {{"Body", body}}; }
};

struct SwitchStatement : Node
{
    std::shared_ptr<IdentifierNode> selector;
    std::vector<std::shared_ptr<CaseStatement>> branches;
    std::string label() const override { return "Switch"; }
    Children children() const override
    {
        Children result{{"Selector", selector}};
        for (const auto &branch : branches) result.emplace_back("", branch);
        return result;
    }
};
