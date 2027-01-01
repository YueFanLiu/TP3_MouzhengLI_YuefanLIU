#pragma once
#include <string>

enum class TokenType
{
    Case, Default, Int, StringKw, Prints,
    Comparison, Arth, Var, IntLit, String
};

struct Token
{
    TokenType type{TokenType::Var};
    std::string value;
    int line{0};
};
