#pragma once
#include "ast.hpp"

// Optional static checks; parsing itself always follows the TP1 grammar.
void check_semantics(const NodePtr &root);
