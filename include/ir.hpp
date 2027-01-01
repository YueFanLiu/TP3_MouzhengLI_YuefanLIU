#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "ast.hpp"

enum class IRKind
{
    Assignment,
    Jump,
    Label,
    Compare,
    Print
};

struct IRInstr
{
    virtual ~IRInstr() = default;
    virtual IRKind kind() const = 0;
};

struct AssignmentCode : IRInstr
{
    std::string var;
    std::string left;
    std::string op;    // empty if none
    std::string right; // may be empty
    IRKind kind() const override { return IRKind::Assignment; }
};

struct JumpCode : IRInstr
{
    std::string dist;
    IRKind kind() const override { return IRKind::Jump; }
};

struct LabelCode : IRInstr
{
    std::string label;
    IRKind kind() const override { return IRKind::Label; }
};

struct CompareCodeIR : IRInstr
{
    std::string left;
    std::string operation;
    std::string right;
    std::string jump;
    IRKind kind() const override { return IRKind::Compare; }
};

struct PrintCodeIR : IRInstr
{
    std::string type; // "string" or "int"
    std::string value;
    IRKind kind() const override { return IRKind::Print; }
};

struct InterCodeArray
{
    std::vector<std::shared_ptr<IRInstr>> code;
    void append(const std::shared_ptr<IRInstr> &n) { code.push_back(n); }
};

struct GeneratedIR
{
    InterCodeArray code;
    std::unordered_map<std::string, std::string> identifiers;
    std::unordered_map<std::string, std::string> constants;
};

void print_ir(const GeneratedIR &ir, std::ostream &out);

class IntermediateCodeGen
{
public:
    explicit IntermediateCodeGen(const std::shared_ptr<Node> &root);
    GeneratedIR get();

private:
    std::string variable_symbol(const std::string &name) const;
    std::string exec_expr(const NodePtr &n);
    void exec_assignment(const std::shared_ptr<Assignment> &a);
    void exec_if(const std::shared_ptr<IfStatement> &i);
    void exec_loop(const std::shared_ptr<Condition> &condition, const NodePtr &body,
                   const NodePtr &update);
    void exec_switch(const std::shared_ptr<SwitchStatement> &selection);
    void exec_condition(const std::shared_ptr<Condition> &c, const std::string &target);
    void exec_print(const std::shared_ptr<PrintStatement> &p);
    void exec_declaration(const std::shared_ptr<Declaration> &d);
    void exec_statement(const NodePtr &n);
    std::string nextTemp();
    std::string nextLabel();
    std::string nextStringSym();

private:
    InterCodeArray arr;
    std::unordered_map<std::string, std::string> identifiers;
    std::unordered_map<std::string, std::string> constants;
    std::vector<std::unordered_map<std::string, std::string>> scopes;
    int tCounter{1};
    int lCounter{1};
    int sCounter{1};
    int bindingCounter{1};
};
