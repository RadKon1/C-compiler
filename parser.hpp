#include <variant>
#include <string>
#include <cassert>
#include "lexer.hpp"

// shit for abstract syntax tree (AST)

struct ConstIntLiteralExpr;

using Expr = std::variant<ConstIntLiteralExpr>;

struct ConstIntLiteralExpr {
    int val;
};



struct ReturnStatement {
    Expr return_expr;
};

using Statement = std::variant<ReturnStatement>;


struct Identifier {
    std::string val;
};

struct FunctionDefinition {
    Identifier function_name;
    Statement function_body;
};

struct Program {
    FunctionDefinition func;
};


// now we will write a recursive descent parser (RDP)


// for each non-terminal symbol I need to write a parse function.
// here are function I need to write:
// program, function, statement, exp, identifier, int

void expect(Token expected, Token token);

ConstIntLiteralExpr parse_int_expr(const std::vector<TokenData>& tokens, size_t& cursor);
Expr parse_expression(const std::vector<TokenData>& tokens, size_t& cursor);
Statement parse_statement(const std::vector<TokenData>&tokens, size_t& cursor);
Identifier parse_identifier(const std::vector<TokenData>& tokens, size_t& cursor);
FunctionDefinition parse_function(const std::vector<TokenData>& tokens, size_t& cursor);
Program parse_program(const std::vector<TokenData>& tokens);
