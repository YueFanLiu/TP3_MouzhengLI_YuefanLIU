/* C++ like pseudo code scanner, adapted from Task 03.
   Authors: Mouzheng LI and Yuefan LIU */
%option noyywrap nodefault nounput noinput yylineno

%{
#include <stdexcept>
#include <string>
#include "parser.tab.hpp"
#include "scanner.hpp"

using Parser = yy::parser;
#define YY_DECL Parser::symbol_type yylex()
#define yyterminate() return Parser::make_YYEOF()

static Token scanned(TokenType type, const char *text, int length, int line)
{
    return Token{type, std::string(text, length), line};
}
%}

DIGIT       [0-9]
IDENTIFIER  [A-Za-z_][A-Za-z0-9_]*
NUMBER      {DIGIT}+
STRING      \"[^\"\r\n]*\"
WHITESPACE  [ \t\r\n\f]+

%%

"int"       { return Parser::make_T_INT(scanned(TokenType::Int, yytext, yyleng, yylineno)); }
"string"    { return Parser::make_T_STRINGKW(scanned(TokenType::StringKw, yytext, yyleng, yylineno)); }
"if"        { return Parser::make_T_IF(); }
"else"      { return Parser::make_T_ELSE(); }
"while"     { return Parser::make_T_WHILE(); }
"for"       { return Parser::make_T_FOR(); }
"switch"    { return Parser::make_T_SWITCH(); }
"case"      { return Parser::make_T_CASE(scanned(TokenType::Case, yytext, yyleng, yylineno)); }
"default"   { return Parser::make_T_DEFAULT(scanned(TokenType::Default, yytext, yyleng, yylineno)); }
"break"     { return Parser::make_T_BREAK(); }
"print"     { return Parser::make_T_PRINT(); }
"prints"    { return Parser::make_T_PRINTS(scanned(TokenType::Prints, yytext, yyleng, yylineno)); }

{STRING}     { return Parser::make_T_STRING(scanned(TokenType::String, yytext, yyleng, yylineno)); }
{NUMBER}     { return Parser::make_T_INTLIT(scanned(TokenType::IntLit, yytext, yyleng, yylineno)); }
{IDENTIFIER} { return Parser::make_T_VAR(scanned(TokenType::Var, yytext, yyleng, yylineno)); }

">="|"<="|"=="|"!="|">"|"<" { return Parser::make_T_COMPARISON(scanned(TokenType::Comparison, yytext, yyleng, yylineno)); }
"="         { return Parser::make_T_ASSIGN(); }
"+"         { return Parser::make_T_PLUS(scanned(TokenType::Arth, yytext, yyleng, yylineno)); }
"-"         { return Parser::make_T_MINUS(scanned(TokenType::Arth, yytext, yyleng, yylineno)); }
"*"         { return Parser::make_T_STAR(scanned(TokenType::Arth, yytext, yyleng, yylineno)); }
"/"         { return Parser::make_T_SLASH(scanned(TokenType::Arth, yytext, yyleng, yylineno)); }
"("         { return Parser::make_T_LPAREN(); }
")"         { return Parser::make_T_RPAREN(); }
"{"         { return Parser::make_T_LBRACE(); }
"}"         { return Parser::make_T_RBRACE(); }
";"         { return Parser::make_T_SEMICOLON(); }
","         { return Parser::make_T_COMMA(); }
":"         { return Parser::make_T_COLON(); }

"//"[^\r\n]*|"#"[^\r\n]* { /* Skip line comments, including at EOF. */ }
{WHITESPACE} { /* Flex tracks line numbers. */ }

\"[^\"\r\n]* {
    throw std::runtime_error("Lexical error in line " + std::to_string(yylineno)
                             + ": string has no closing quote");
}
. {
    throw std::runtime_error("Lexical error in line " + std::to_string(yylineno)
                             + ": unknown character '" + std::string(yytext, yyleng) + "'");
}

%%
