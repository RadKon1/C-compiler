#pragma once
#include <variant>
#include <string>
#include <cassert>
#include <memory>
#include "lexer.hpp"

namespace parser {

enum class UnaryOp {
    Complement,
    Negate,
};

struct ConstIntLiteralExpr;
struct UnaryExpr;

using Expr = std::variant<ConstIntLiteralExpr, UnaryExpr>;

struct ConstIntLiteralExpr {
    int val;
};

struct UnaryExpr {
    UnaryOp op;
    std::unique_ptr<Expr> expr;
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


class Parser {
    private:
        const std::vector<TokenData>& m_tokens;
        size_t cursor = 0;
        const TokenData& current() const;
        const TokenData& advance();
        const TokenData& expect(Token expected);

        ConstIntLiteralExpr parse_int_expr();
        UnaryOp parse_unary_op();
        UnaryExpr parse_unary_expr();
        Expr parse_expression();
        Statement parse_statement();
        Identifier parse_identifier();
        FunctionDefinition parse_function();
    public:
        explicit Parser(const std::vector<TokenData>& tokens) : m_tokens(tokens) {}
        Program parse_program();
};

}
