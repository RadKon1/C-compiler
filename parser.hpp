#include <variant>
#include <string>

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
