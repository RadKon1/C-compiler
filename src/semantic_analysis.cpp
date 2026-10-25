#include "semantic_analysis.hpp"
#include "parser.hpp"
#include "overloaded.hpp"
#include <stdexcept>
#include <variant>

using namespace parser;

Identifier make_unique_identifier(Identifier id) {
    return Identifier{ .val = id.val + "." + std::to_string(temporary_variable_counter++) };
}

Declaration SemanticAnalyser::resolve_declaration(Declaration& decl) {
    if (variable_map.contains(decl.id.val)) {
        throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: Duplicate variable declaration");
    }
    Identifier unique_name = make_unique_identifier(decl.id);
    variable_map.insert({decl.id.val, unique_name.val});
    if (decl.init != std::nullopt) {
        decl.init = resolve_expression(*decl.init);
    }
    return Declaration{ .id = unique_name, .init = std::move(decl.init) };
}

Expr SemanticAnalyser::resolve_expression(Expr& expr) {
    return std::visit<Expr>(overloaded{
        [this](AssignmentExpr& assign_expr) {
            if (!std::holds_alternative<VarExpr>(*assign_expr.lvalue)) {
                throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: Left side of assignment must be a variable");
            }
            return AssignmentExpr {
                .lvalue = std::make_unique<Expr>(resolve_expression(*assign_expr.lvalue)),
                .rvalue = std::make_unique<Expr>(resolve_expression(*assign_expr.rvalue))
            };
        },
        [this](VarExpr& var_expr) {
            if (variable_map.contains(var_expr.id.val)) {
                return VarExpr{ .id = Identifier{variable_map.at(var_expr.id.val)} };
            } else {
                throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: Undeclared variable!");
            }
        },
        [](ConstIntLiteralExpr& expr) { return expr; },
        [this](UnaryExpr& un_expr) {
            return UnaryExpr {
            .op = un_expr.op,
            .expr = std::make_unique<Expr>(resolve_expression(*un_expr.expr))
            };
        },
        [this](BinaryExpr& bin_expr) {
            return BinaryExpr {
                .op = bin_expr.op,
                .expr_l = std::make_unique<Expr>(resolve_expression(*bin_expr.expr_l)),
                .expr_r = std::make_unique<Expr>(resolve_expression(*bin_expr.expr_r)),
            };
        },
    }, expr);
}


Statement SemanticAnalyser::resolve_statement(Statement& stmt) {
    return std::visit<Statement>(overloaded{
        [this](ReturnStatement& ret_stmt) {
            return ReturnStatement{
                .return_expr = resolve_expression(ret_stmt.return_expr) };
        },
        [this](ExpressionStatement& expr_stmt) {
            return ExpressionStatement{
                .expression = resolve_expression(expr_stmt.expression) };
        },
        [](NullStatement) { return NullStatement{}; }
    }, stmt);
}


void SemanticAnalyser::AnalyseProgramSemantics(Program& program) {
    temporary_variable_counter = 0;
    for (auto& block_item : program.func_definition.body) {
        std::visit(overloaded{
            [this](Statement& statement) {
                statement = resolve_statement(statement);
            },
            [this](Declaration& decl) {
                decl = resolve_declaration(decl);
            }
        }, block_item);
    }
}
