#pragma once
#include <variant>
#include <vector>
#include <string>
#include <cassert>
#include <memory>
#include <optional>
#include "lexer.hpp"

namespace parser {


struct Identifier {
    std::string val;
};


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
struct VarExpr;
struct AssignmentExpr;
struct ConditionalExpr;


using Expr = std::variant<ConstIntLiteralExpr, UnaryExpr, BinaryExpr,
VarExpr, AssignmentExpr, ConditionalExpr>;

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

struct VarExpr {
    Identifier id;
};

struct AssignmentExpr {
    std::unique_ptr<Expr> lvalue;
    std::unique_ptr<Expr> rvalue;
};

struct ConditionalExpr {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
};




struct ReturnStatement;
struct ExpressionStatement;
struct NullStatement;
struct IfStatement;
struct CompoundStatement;
struct BreakStatement;
struct ContinueStatement;
struct WhileStatement;
struct DoWhileStatement;
struct ForStatement;

struct InitDecl;
struct InitExpr;

using Statement = std::variant<ReturnStatement, ExpressionStatement, NullStatement, IfStatement, CompoundStatement,
BreakStatement, ContinueStatement, WhileStatement, DoWhileStatement, ForStatement>;

struct ReturnStatement {
    Expr return_expr;
};
struct ExpressionStatement {
    Expr expression;
};
struct NullStatement {};
struct IfStatement {
    Expr condition;
    std::unique_ptr<Statement> then_branch;
    std::unique_ptr<Statement> else_branch;
};
struct BreakStatement {
    Identifier label;
};
struct ContinueStatement {
    Identifier label;
};
struct WhileStatement {
    Expr condition;
    std::unique_ptr<Statement> body;
    Identifier label;
};
struct DoWhileStatement {
    std::unique_ptr<Statement> body;
    Expr condition;
    Identifier label;
};
struct ForStatement {
    std::unique_ptr<std::variant<InitDecl, InitExpr>> for_init;
    std::optional<Expr> condition;
    std::optional<Expr> post;
    std::unique_ptr<Statement> body;
    Identifier label;
};


struct Declaration {
    Identifier id;
    std::optional<Expr> init;
};


using BlockItem = std::variant<Statement, Declaration>;

struct Block {
    std::vector<BlockItem> block_items;
};

struct CompoundStatement {
    Block block;
};

struct Function {
    Identifier function_name;
    Block body;
};


struct InitDecl {
    Declaration decl;
};
struct InitExpr {
    std::optional<Expr> expr;
};




struct Program {
    Function func_definition;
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
        std::variant<InitDecl, InitExpr> parse_for_init();
        Expr parse_expression(PrecedenceLevel min_precedence);
        Expr parse_factor();
        Statement parse_statement();
        Declaration parse_declaration();
        Identifier parse_identifier();
        BlockItem parse_block_item();
        Block parse_block();
        Function parse_function();
    public:
        explicit Parser(const std::vector<TokenData>& tokens) : m_tokens(tokens) {}
        Program parse_program();
};

}
