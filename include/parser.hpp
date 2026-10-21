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
    Not,
};

enum class BinaryOp {
    Add,
    Subtract,
    Multiply,
    Divide,
    Remainder,
    BinaryAnd,
    BinaryOr,
    Xor,
    Lshift,
    Rshift,
    And,
    Or,
    Equal,
    NotEqual,
    LessThan,
    LessOrEqual,
    GreaterThan,
    GreaterOrEqual,
};

using PrecedenceLevel = int;

struct ConstIntLiteralExpr;
struct UnaryExpr;
struct BinaryExpr;


using Expr = std::variant<ConstIntLiteralExpr, UnaryExpr, BinaryExpr>;

struct ConstIntLiteralExpr {
    int val;
};

struct UnaryExpr {
    UnaryOp op;
    std::unique_ptr<Expr> expr;
};

struct BinaryExpr {
    BinaryOp op;
    std::unique_ptr<Expr> expr_l;
    std::unique_ptr<Expr> expr_r;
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

        PrecedenceLevel precedence(Token token);

        ConstIntLiteralExpr parse_int_expr();
        UnaryOp parse_unary_op();
        BinaryOp parse_binary_op();
        UnaryExpr parse_unary_expr();
        Expr parse_expression(PrecedenceLevel min_precedence);
        Expr parse_factor();
        Statement parse_statement();
        Identifier parse_identifier();
        FunctionDefinition parse_function();
    public:
        explicit Parser(const std::vector<TokenData>& tokens) : m_tokens(tokens) {}
        Program parse_program();
};

}
