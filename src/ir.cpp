#include "ir.hpp"
#include <iomanip>
#include <map>
#include <ostream>
#include <stdexcept>

static std::shared_ptr<AssignmentCode> make_assign(const std::string &v, const std::string &l, const std::string &op, const std::string &r)
{
    auto a = std::make_shared<AssignmentCode>();
    a->var = v;
    a->left = l;
    a->op = op;
    a->right = r;
    return a;
}
static std::shared_ptr<JumpCode> make_jump(const std::string &d)
{
    auto j = std::make_shared<JumpCode>();
    j->dist = d;
    return j;
}
static std::shared_ptr<LabelCode> make_label(const std::string &l)
{
    auto x = std::make_shared<LabelCode>();
    x->label = l;
    return x;
}
static std::shared_ptr<CompareCodeIR> make_compare(const std::string &l, const std::string &op, const std::string &r, const std::string &j)
{
    auto c = std::make_shared<CompareCodeIR>();
    c->left = l;
    c->operation = op;
    c->right = r;
    c->jump = j;
    return c;
}
static std::shared_ptr<PrintCodeIR> make_print(const std::string &t, const std::string &v)
{
    auto p = std::make_shared<PrintCodeIR>();
    p->type = t;
    p->value = v;
    return p;
}

IntermediateCodeGen::IntermediateCodeGen(const NodePtr &root) : scopes(1)
{
    exec_statement(root);
}

GeneratedIR IntermediateCodeGen::get() { return GeneratedIR{arr, identifiers, constants}; }

std::string IntermediateCodeGen::nextTemp() { return "T" + std::to_string(tCounter++); }
std::string IntermediateCodeGen::nextLabel() { return "L" + std::to_string(lCounter++); }
std::string IntermediateCodeGen::nextStringSym() { return "S" + std::to_string(sCounter++); }

std::string IntermediateCodeGen::variable_symbol(const std::string &name) const
{
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope)
    {
        const auto binding = scope->find(name);
        if (binding != scope->end()) return binding->second;
    }
    // As in TP2, declarations are only required in --check mode.
    return "V" + name;
}

std::string IntermediateCodeGen::exec_expr(const NodePtr &n)
{
    if (auto id = std::dynamic_pointer_cast<IdentifierNode>(n))
        return variable_symbol(id->getValue());
    if (auto num = std::dynamic_pointer_cast<NumberNode>(n))
        return num->getValue();
    if (auto bin = std::dynamic_pointer_cast<BinOpNode>(n))
    {
        auto left = exec_expr(bin->left);
        auto right = exec_expr(bin->right);
        auto result = nextTemp();
        identifiers[result] = "int";
        arr.append(make_assign(result, left, bin->op_tok.value, right));
        return result;
    }
    throw std::logic_error("Unsupported expression in IR generation");
}

void IntermediateCodeGen::exec_assignment(const std::shared_ptr<Assignment> &a)
{
    auto right = exec_expr(a->expression);
    arr.append(make_assign(variable_symbol(a->identifier.value), right, "", ""));
}

void IntermediateCodeGen::exec_condition(const std::shared_ptr<Condition> &c,
                                         const std::string &target)
{
    auto left = exec_expr(c->left);
    auto right = exec_expr(c->right);
    arr.append(make_compare(left, c->comparison.value, right, target));
}

void IntermediateCodeGen::exec_if(const std::shared_ptr<IfStatement> &i)
{
    const auto then_label = nextLabel();
    const auto end_label = nextLabel();
    const auto false_label = i->else_body ? nextLabel() : end_label;

    exec_condition(i->condition, then_label);
    arr.append(make_jump(false_label));
    arr.append(make_label(then_label));
    exec_statement(i->then_body);
    if (i->else_body)
    {
        arr.append(make_jump(end_label));
        arr.append(make_label(false_label));
        exec_statement(i->else_body);
    }
    arr.append(make_label(end_label));
}

void IntermediateCodeGen::exec_loop(const std::shared_ptr<Condition> &condition,
                                    const NodePtr &body, const NodePtr &update)
{
    const auto start_label = nextLabel();
    arr.append(make_label(start_label));

    std::string end_label;
    if (condition)
    {
        const auto body_label = nextLabel();
        end_label = nextLabel();
        exec_condition(condition, body_label);
        arr.append(make_jump(end_label));
        arr.append(make_label(body_label));
    }
    exec_statement(body);
    exec_statement(update);
    arr.append(make_jump(start_label));
    if (condition) arr.append(make_label(end_label));
}

void IntermediateCodeGen::exec_switch(const std::shared_ptr<SwitchStatement> &selection)
{
    const auto selector = exec_expr(selection->selector);
    const auto end_label = nextLabel();
    auto default_label = end_label;
    std::vector<std::string> branch_labels;
    branch_labels.reserve(selection->branches.size());

    // Dispatch before emitting the bodies. Adjacent bodies allow fallthrough.
    for (const auto &branch : selection->branches)
    {
        branch_labels.push_back(nextLabel());
        if (branch->keyword.type == TokenType::Default)
            default_label = branch_labels.back();
        else
            arr.append(make_compare(selector, "==", branch->value.value, branch_labels.back()));
    }
    arr.append(make_jump(default_label));

    scopes.emplace_back();
    for (std::size_t i = 0; i < selection->branches.size(); ++i)
    {
        arr.append(make_label(branch_labels[i]));
        for (const auto &item : selection->branches[i]->body->items)
        {
            if (std::dynamic_pointer_cast<BreakStatement>(item))
                arr.append(make_jump(end_label));
            else
                exec_statement(item);
        }
    }
    scopes.pop_back();
    arr.append(make_label(end_label));
}

void IntermediateCodeGen::exec_print(const std::shared_ptr<PrintStatement> &p)
{
    for (const auto &arg : p->arguments)
    {
        if (auto str = std::dynamic_pointer_cast<StringNode>(arg))
        {
            const auto symbol = nextStringSym();
            const auto &literal = str->tok.value;
            constants[symbol] = literal.substr(1, literal.size() - 2);
            arr.append(make_print("string", symbol));
        }
        else
        {
            const auto operand = exec_expr(arg);
            const auto declared = identifiers.find(operand);
            const bool is_string = declared != identifiers.end() && declared->second == "string";
            arr.append(make_print(is_string ? "string" : "int", operand));
        }
    }
}

void IntermediateCodeGen::exec_declaration(const std::shared_ptr<Declaration> &d)
{
    for (const auto &id : d->identifiers)
    {
        const auto base = "V" + id.value;
        auto symbol = base;
        if (identifiers.count(symbol))
            symbol += "." + std::to_string(bindingCounter++);
        scopes.back()[id.value] = symbol;
        identifiers[symbol] = d->declaration_type.value;

        if (d->initializer)
        {
            auto value = exec_expr(d->initializer);
            arr.append(make_assign(symbol, value, "", ""));
        }
    }
}

void IntermediateCodeGen::exec_statement(const NodePtr &n)
{
    if (!n)
        return;
    if (auto st = std::dynamic_pointer_cast<Statement>(n))
    {
        scopes.emplace_back();
        for (const auto &item : st->items)
            exec_statement(item);
        scopes.pop_back();
    }
    else if (auto is = std::dynamic_pointer_cast<IfStatement>(n))
        exec_if(is);
    else if (auto wh = std::dynamic_pointer_cast<WhileStatement>(n))
        exec_loop(wh->condition, wh->body, nullptr);
    else if (auto loop = std::dynamic_pointer_cast<ForStatement>(n))
    {
        exec_statement(loop->initialization);
        exec_loop(loop->condition, loop->body, loop->update);
    }
    else if (auto sw = std::dynamic_pointer_cast<SwitchStatement>(n))
        exec_switch(sw);
    else if (auto pr = std::dynamic_pointer_cast<PrintStatement>(n))
        exec_print(pr);
    else if (auto de = std::dynamic_pointer_cast<Declaration>(n))
        exec_declaration(de);
    else if (auto asg = std::dynamic_pointer_cast<Assignment>(n))
        exec_assignment(asg);
    else
        throw std::logic_error("Unsupported statement in IR generation");
}

void print_ir(const GeneratedIR &ir, std::ostream &out)
{
    for (const auto &instruction : ir.code.code)
    {
        switch (instruction->kind())
        {
        case IRKind::Assignment:
        {
            const auto &a = static_cast<const AssignmentCode &>(*instruction);
            out << a.var << " = " << a.left;
            if (!a.op.empty()) out << ' ' << a.op << ' ' << a.right;
            out << '\n';
            break;
        }
        case IRKind::Jump:
            out << "goto " << static_cast<const JumpCode &>(*instruction).dist << '\n';
            break;
        case IRKind::Label:
            out << static_cast<const LabelCode &>(*instruction).label << ":\n";
            break;
        case IRKind::Compare:
        {
            const auto &c = static_cast<const CompareCodeIR &>(*instruction);
            out << "if " << c.left << ' ' << c.operation << ' ' << c.right
                << " goto " << c.jump << '\n';
            break;
        }
        case IRKind::Print:
        {
            const auto &p = static_cast<const PrintCodeIR &>(*instruction);
            out << "print " << p.type << ' ' << p.value << '\n';
            break;
        }
        }
    }
    if (!ir.constants.empty())
    {
        out << "\nString constants\n";
        std::map<std::string, std::string> ordered(ir.constants.begin(), ir.constants.end());
        for (const auto &[symbol, value] : ordered)
            out << symbol << " = " << std::quoted(value) << '\n';
    }
}
