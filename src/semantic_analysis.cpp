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
    if (variable_stack.back().contains(decl.id.val)) {
        throw std::runtime_error("ERROR: SEMANTIC_ANALYSIS: Duplicate Variable Declaration");
    }
    Identifier unique_name = make_unique_identifier(decl.id);
    variable_stack.back().insert({decl.id.val, unique_name.val});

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
            for (auto it = variable_stack.rbegin(); it != variable_stack.rend(); ++it) {
                if (auto found = it->find(var_expr.id.val); found != it->end())
                    return VarExpr{ .id = Identifier{ found->second }};
            }
            throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: Undeclared variable!");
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
        [this](ConditionalExpr& cond_expr) {
            return ConditionalExpr{
                .condition = std::make_unique<Expr>(resolve_expression(*cond_expr.condition)),
                .left = std::make_unique<Expr>(resolve_expression(*cond_expr.left)),
                .right = std::make_unique<Expr>(resolve_expression(*cond_expr.right))
            };
        }
    }, expr);
}


std::variant<parser::InitDecl, parser::InitExpr> SemanticAnalyser::resolve_for_init(std::variant<parser::InitDecl, parser::InitExpr>& for_init) {
    return std::visit<std::variant<parser::InitDecl, parser::InitExpr>>(overloaded{
        [this](parser::InitDecl& init_decl) {
            return InitDecl{ .decl = resolve_declaration(init_decl.decl) };
        },
        [this](parser::InitExpr& init_expr) {
            return InitExpr{ .expr = resolve_optional_expr(std::move(init_expr.expr)) };
        }
    }, for_init);
}

std::optional<parser::Expr> SemanticAnalyser::resolve_optional_expr(std::optional<parser::Expr> expr) {
    if (expr) {
        return resolve_expression(*expr);
    }
    return expr;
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
        [](NullStatement) { return NullStatement{}; },
        [this](IfStatement& if_stmt) {
            return IfStatement{
                .condition = resolve_expression(if_stmt.condition),
                .then_branch = std::make_unique<Statement>(resolve_statement(*if_stmt.then_branch)),
                .else_branch = if_stmt.else_branch
                    ? std::make_unique<Statement>(resolve_statement(*if_stmt.else_branch))
                    : nullptr
            };
        },
        [this](CompoundStatement& comp_stmt) {
            resolve_block(comp_stmt.block);
            return std::move(comp_stmt);
        },
        [](BreakStatement& brk_stmt) {
            return brk_stmt;
        },
        [](ContinueStatement& cnt_stmt) {
            return cnt_stmt;
        },
        [this](WhileStatement& wh_stmt) {
            return WhileStatement{
                .condition = resolve_expression(wh_stmt.condition),
                .body = std::make_unique<Statement>(resolve_statement(*wh_stmt.body)),
                .label = wh_stmt.label
            };
        },
        [this](DoWhileStatement& do_wh_stmt) {
            return DoWhileStatement{
                .body = std::make_unique<Statement>(resolve_statement(*do_wh_stmt.body)),
                .condition = resolve_expression(do_wh_stmt.condition),
                .label = do_wh_stmt.label
            };
        },
        [this](ForStatement& for_stmt) {
            variable_stack.emplace_back();

            auto init = resolve_for_init(*for_stmt.for_init);
            auto cond = resolve_optional_expr(std::move(for_stmt.condition));
            auto post = resolve_optional_expr(std::move(for_stmt.post));
            Statement body = resolve_statement(*for_stmt.body);

            variable_stack.pop_back();
            return ForStatement{
                .for_init = std::make_unique<std::variant<InitDecl, InitExpr>>(std::move(init)),
                .condition = std::move(cond),
                .post = std::move(post),
                .body = std::make_unique<parser::Statement>(std::move(body)),
                .label = for_stmt.label
            };
        }
    }, stmt);
}

void SemanticAnalyser::resolve_block(parser::Block& block) {
    variable_stack.emplace_back();
    for (auto& block_item : block.block_items) {
        std::visit(overloaded{
            [this](Statement& statement) {
                statement = resolve_statement(statement);
            },
            [this](Declaration& decl) {
                decl = resolve_declaration(decl);
            }
        }, block_item);
    }
    variable_stack.pop_back();
}

void SemanticAnalyser::AnalyseProgramSemantics(Program& program) {
    temporary_variable_counter = 0;
    resolve_block(program.func_definition.body);
}
