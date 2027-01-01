#include "ast_printer.hpp"
#include <functional>
#include <ostream>

namespace
{
void print_node(const NodePtr &node, std::ostream &out, const std::string &prefix,
                bool last, const std::string &role, bool root)
{
    out << prefix;
    if (!root) out << (last ? "`- " : "|- ");
    if (!role.empty()) out << role << ": ";
    out << (node ? node->label() : "(omitted)") << '\n';
    if (!node) return;
    const auto children = node->children();
    const auto next_prefix = prefix + (root ? "" : (last ? "   " : "|  "));
    for (size_t i = 0; i < children.size(); ++i)
        print_node(children[i].second, out, next_prefix, i + 1 == children.size(),
                   children[i].first, false);
}

std::string escape_dot(const std::string &text)
{
    std::string result;
    for (char c : text)
    {
        if (c == '\\' || c == '"') result += '\\';
        if (c == '\n') result += "\\n";
        else if (c == '\r') result += "\\r";
        else if (c == '\t') result += "\\t";
        else result += c;
    }
    return result;
}
}

void print_ast(const NodePtr &root, std::ostream &out)
{
    // Preorder DFS: visit the node, then each child in source/operand order.
    print_node(root, out, "", true, "", true);
}

void write_ast_dot(const NodePtr &root, std::ostream &out)
{
    out << "digraph AST {\n  node [shape=box, fontname=\"Helvetica\"];\n";
    size_t next_id = 0;
    std::function<size_t(const NodePtr &)> visit = [&](const NodePtr &node)
    {
        const size_t id = next_id++;
        out << "  n" << id << " [label=\""
            << escape_dot(node ? node->label() : "(omitted)") << "\"];\n";
        if (node)
        {
            for (const auto &child : node->children())
            {
                const size_t child_id = visit(child.second);
                out << "  n" << id << " -> n" << child_id
                    << " [label=\"" << escape_dot(child.first) << "\"];\n";
            }
        }
        return id;
    };
    visit(root);
    out << "}\n";
}
