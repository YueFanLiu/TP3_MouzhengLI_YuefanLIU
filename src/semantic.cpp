#include "semantic.hpp"
#include <stdexcept>
#include <unordered_set>
#include <vector>

namespace
{
class Checker
{
    std::vector<std::unordered_set<std::string>> scopes;

    [[noreturn]] void error(const Token &token, const std::string &message)
    {
        throw std::runtime_error("Semantic error in line " + std::to_string(token.line) + ": " + message);
    }

    void require_declared(const Token &token)
    {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it)
            if (it->count(token.value)) return;
        error(token, "undeclared variable '" + token.value + "'");
    }

    void sequence(const std::shared_ptr<Statement> &body)
    {
        for (const auto &item : body->items) visit(item);
    }

public:
    void visit(const NodePtr &node)
    {
        if (!node) return;
        if (auto declaration = std::dynamic_pointer_cast<Declaration>(node))
        {
            for (const auto &id : declaration->identifiers)
                if (!scopes.back().insert(id.value).second)
                    error(id, "duplicate declaration of '" + id.value + "' in the same scope");
            visit(declaration->initializer);
        }
        else if (auto id = std::dynamic_pointer_cast<IdentifierNode>(node))
            require_declared(id->tok);
        else if (auto assignment = std::dynamic_pointer_cast<Assignment>(node))
        {
            require_declared(assignment->identifier);
            visit(assignment->expression);
        }
        else if (auto body = std::dynamic_pointer_cast<Statement>(node))
        {
            scopes.emplace_back();
            sequence(body);
            scopes.pop_back();
        }
        else if (auto selection = std::dynamic_pointer_cast<SwitchStatement>(node))
        {
            visit(selection->selector);
            // Case labels do not introduce braces: all branches share one scope.
            scopes.emplace_back();
            std::unordered_set<std::string> labels;
            for (const auto &branch : selection->branches)
            {
                if (branch->keyword.type == TokenType::Case)
                {
                    const auto &text = branch->value.value;
                    const auto first = text.find_first_not_of('0');
                    const auto canonical = first == std::string::npos ? "0" : text.substr(first);
                    if (!labels.insert(canonical).second)
                        error(branch->value, "duplicate case value '" + text + "'");
                }
                sequence(branch->body);
            }
            scopes.pop_back();
        }
        else
            for (const auto &child : node->children()) visit(child.second);
    }
};
}

void check_semantics(const NodePtr &root)
{
    Checker checker;
    checker.visit(root);
}
