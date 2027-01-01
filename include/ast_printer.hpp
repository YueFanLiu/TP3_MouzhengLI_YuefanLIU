#pragma once
#include <iosfwd>
#include "ast.hpp"

void print_ast(const NodePtr &root, std::ostream &out);
void write_ast_dot(const NodePtr &root, std::ostream &out);
