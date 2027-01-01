%skeleton "lalr1.cc"
%require "3.6"
%define api.value.type variant
%define api.token.constructor
%define parse.error detailed
%define parse.lac full
%expect 0

%code requires {
    #include "ast.hpp"
}

%parse-param { NodePtr &root }

%code {
    #include <stdexcept>
    #include <utility>

    yy::parser::symbol_type yylex();
    extern int yylineno;

    static NodePtr binary(NodePtr left, Token op, NodePtr right)
    {
        auto node = std::make_shared<BinOpNode>();
        node->left = std::move(left);
        node->op_tok = std::move(op);
        node->right = std::move(right);
        return node;
    }

    static NodePtr declaration_node(Token type, std::vector<Token> names, NodePtr initializer = {})
    {
        auto node = std::make_shared<Declaration>();
        node->declaration_type = std::move(type);
        node->identifiers = std::move(names);
        node->initializer = std::move(initializer);
        return node;
    }
}

%token <Token> T_INT "int" T_STRINGKW "string" T_PRINTS "prints"
%token <Token> T_VAR "identifier" T_INTLIT "integer" T_STRING "string literal"
%token <Token> T_COMPARISON "comparison operator"
%token <Token> T_PLUS "+" T_MINUS "-" T_STAR "*" T_SLASH "/"
%token <Token> T_CASE "case" T_DEFAULT "default"
%token T_IF "if" T_ELSE "else" T_WHILE "while" T_FOR "for"
%token T_SWITCH "switch" T_BREAK "break" T_PRINT "print"
%token T_ASSIGN "=" T_LPAREN "(" T_RPAREN ")" T_LBRACE "{" T_RBRACE "}"
%token T_SEMICOLON ";" T_COMMA "," T_COLON ":"

%nterm <NodePtr> statement declaration printing print_argument expr term factor
%nterm <std::shared_ptr<Statement>> statements block branch_body
%nterm <std::shared_ptr<Assignment>> assignment optional_assignment
%nterm <std::shared_ptr<Condition>> condition optional_condition
%nterm <std::shared_ptr<CaseStatement>> case_branch optional_default
%nterm <std::vector<std::shared_ptr<CaseStatement>>> case_list
%nterm <std::vector<NodePtr>> print_arguments
%nterm <std::vector<Token>> identifier_list
%nterm <Token> identifier

%start program

%%

program
    : statements
      {
          $1->is_program = true;
          root = std::move($1);
      }
    ;

statements
    : %empty
      { $$ = std::make_shared<Statement>(); }
    | statements statement
      {
          $1->items.push_back(std::move($2));
          $$ = std::move($1);
      }
    ;

block
    : "{" statements "}" { $$ = std::move($2); }
    ;

statement
    : declaration               { $$ = std::move($1); }
    | assignment ";"            { $$ = std::move($1); }
    | printing                  { $$ = std::move($1); }
    | block                     { $$ = std::move($1); }
    | "if" "(" condition ")" block
      {
          auto node = std::make_shared<IfStatement>();
          node->condition = std::move($3);
          node->then_body = std::move($5);
          $$ = std::move(node);
      }
    | "if" "(" condition ")" block "else" block
      {
          auto node = std::make_shared<IfStatement>();
          node->condition = std::move($3);
          node->then_body = std::move($5);
          node->else_body = std::move($7);
          $$ = std::move(node);
      }
    | "while" "(" condition ")" block
      {
          auto node = std::make_shared<WhileStatement>();
          node->condition = std::move($3);
          node->body = std::move($5);
          $$ = std::move(node);
      }
    | "for" "(" optional_assignment ";" optional_condition ";" optional_assignment ")" block
      {
          auto node = std::make_shared<ForStatement>();
          node->initialization = std::move($3);
          node->condition = std::move($5);
          node->update = std::move($7);
          node->body = std::move($9);
          $$ = std::move(node);
      }
    | "switch" "(" identifier ")" "{" case_list optional_default "}"
      {
          auto node = std::make_shared<SwitchStatement>();
          node->selector = std::make_shared<IdentifierNode>(std::move($3));
          node->branches = std::move($6);
          if ($7) node->branches.push_back(std::move($7));
          $$ = std::move(node);
      }
    ;

case_list
    : %empty { $$ = {}; }
    | case_list case_branch
      {
          $1.push_back(std::move($2));
          $$ = std::move($1);
      }
    ;

case_branch
    : "case" "integer" ":" branch_body
      {
          $$ = std::make_shared<CaseStatement>();
          $$->keyword = std::move($1);
          $$->value = std::move($2);
          $$->body = std::move($4);
      }
    ;

optional_default
    : %empty { $$ = nullptr; }
    | "default" ":" branch_body
      {
          $$ = std::make_shared<CaseStatement>();
          $$->keyword = std::move($1);
          $$->body = std::move($3);
      }
    ;

branch_body
    : statements { $$ = std::move($1); }
    | statements "break" ";"
      {
          $1->items.push_back(std::make_shared<BreakStatement>());
          $$ = std::move($1);
      }
    ;

declaration
    : "int" identifier_list ";"    { $$ = declaration_node(std::move($1), std::move($2)); }
    | "string" identifier_list ";" { $$ = declaration_node(std::move($1), std::move($2)); }
    | "int" identifier "=" expr ";"
      { $$ = declaration_node(std::move($1), {std::move($2)}, std::move($4)); }
    ;

identifier_list
    : identifier { $$.push_back(std::move($1)); }
    | identifier_list "," identifier
      {
          $1.push_back(std::move($3));
          $$ = std::move($1);
      }
    ;

// The two added keywords remain usable as TP2 variable names.
identifier
    : "identifier" { $$ = std::move($1); }
    | "string"     { $1.type = TokenType::Var; $$ = std::move($1); }
    | "prints"     { $1.type = TokenType::Var; $$ = std::move($1); }
    ;

assignment
    : identifier "=" expr
      {
          $$ = std::make_shared<Assignment>();
          $$->identifier = std::move($1);
          $$->expression = std::move($3);
      }
    ;

optional_assignment
    : %empty     { $$ = nullptr; }
    | assignment { $$ = std::move($1); }
    ;

condition
    : expr "comparison operator" expr
      {
          $$ = std::make_shared<Condition>();
          $$->left = std::move($1);
          $$->comparison = std::move($2);
          $$->right = std::move($3);
      }
    ;

optional_condition
    : %empty   { $$ = nullptr; }
    | condition { $$ = std::move($1); }
    ;

printing
    : "print" "(" print_arguments ")" ";"
      {
          auto node = std::make_shared<PrintStatement>();
          node->arguments = std::move($3);
          $$ = std::move(node);
      }
    | "prints" "(" "string literal" ")" ";"
      {
          auto node = std::make_shared<PrintStatement>();
          node->arguments.push_back(std::make_shared<StringNode>(std::move($3)));
          $$ = std::move(node);
      }
    ;

print_arguments
    : print_argument { $$.push_back(std::move($1)); }
    | print_arguments "," print_argument
      {
          $1.push_back(std::move($3));
          $$ = std::move($1);
      }
    ;

print_argument
    : expr             { $$ = std::move($1); }
    | "string literal" { $$ = std::make_shared<StringNode>(std::move($1)); }
    ;

expr
    : term          { $$ = std::move($1); }
    | expr "+" term { $$ = binary(std::move($1), std::move($2), std::move($3)); }
    | expr "-" term { $$ = binary(std::move($1), std::move($2), std::move($3)); }
    ;

term
    : factor          { $$ = std::move($1); }
    | term "*" factor { $$ = binary(std::move($1), std::move($2), std::move($3)); }
    | term "/" factor { $$ = binary(std::move($1), std::move($2), std::move($3)); }
    ;

factor
    : "integer"    { $$ = std::make_shared<NumberNode>(std::move($1)); }
    | identifier   { $$ = std::make_shared<IdentifierNode>(std::move($1)); }
    | "(" expr ")" { $$ = std::move($2); }
    ;

%%

void yy::parser::error(const std::string &message)
{
    throw std::runtime_error("Syntax error in line " + std::to_string(yylineno)
                             + ": " + message);
}
