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


class Parser {
    private:
        const std::vector<TokenData>& m_tokens;
        size_t cursor = 0;
        const TokenData& current() const;
        const TokenData& advance();
        const TokenData& expect(Token expected);

        ConstIntLiteralExpr parse_int_expr();
        Expr parse_expression();
        Statement parse_statement();
        Identifier parse_identifier();
        FunctionDefinition parse_function();
    public:
        explicit Parser(const std::vector<TokenData>& tokens) : m_tokens(tokens) {}
        Program parse_program();
};
