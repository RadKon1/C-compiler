#include "semantic_analysis.hpp"
#include "parser.hpp"
#include "overloaded.hpp"
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <variant>

using namespace parser;

Identifier make_unique_identifier(Identifier id) {
    return Identifier{ .val = id.val + "." + std::to_string(temporary_variable_counter++) };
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
            for (auto it = declaration_stack.rbegin(); it != declaration_stack.rend(); ++it) {
                if (auto found = it->find(var_expr.id.val); found != it->end())
                    return VarExpr{ .id = Identifier{ found->second.name }};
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
        },
        [this](FunctionCall& func_call) {
            for (auto it = declaration_stack.rbegin(); it != declaration_stack.rend(); ++it) {
                if (auto found = it->find(func_call.name.val); found != it->end()) {
                    Identifier new_name = Identifier{ .val = found->second.name };
                    std::vector<Expr> new_args;
                    for (auto& arg : func_call.args) {
                        new_args.push_back(resolve_expression(arg));
                    }
                    return FunctionCall{ .name = new_name, .args = std::move(new_args) };
                }
            }
            throw std::runtime_error("Undeclared function!");
        }
    }, expr);
}


std::variant<parser::InitDecl, parser::InitExpr> SemanticAnalyser::resolve_for_init(std::variant<parser::InitDecl, parser::InitExpr>& for_init) {
    return std::visit<std::variant<parser::InitDecl, parser::InitExpr>>(overloaded{
        [this](parser::InitDecl& init_decl) {
            return InitDecl{ .decl = resolve_variable_declaration(init_decl.decl) };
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

Statement SemanticAnalyser::label_statement(parser::Statement& stmt, parser::Identifier* current_label) {
    return std::visit<Statement>(overloaded{
        [&](BreakStatement&) {
            if (current_label == nullptr)
                throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: break outside of loop");
            return BreakStatement{ .label = *current_label };
        },
        [&](ContinueStatement& c_stmt) {
            if (current_label == nullptr)
                throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: continue outside of loop");
            return ContinueStatement{ .label = *current_label };
        },
        [&](WhileStatement& wh_stmt) {
            Identifier new_label = make_unique_identifier(Identifier{"while_loop"});
            return WhileStatement{
                .condition = std::move(wh_stmt.condition),
                .body = std::make_unique<Statement>(label_statement(*wh_stmt.body, &new_label)),
                .label = new_label
            };
        },

        [this](DoWhileStatement& do_wh_stmt) {
            Identifier new_label = make_unique_identifier(Identifier{"do_while_loop"});
            return DoWhileStatement{
                .body = std::make_unique<Statement>(label_statement(*do_wh_stmt.body, &new_label)),
                .condition = std::move(do_wh_stmt.condition),
                .label = new_label
            };
        },
        [this](ForStatement& for_stmt) {
             Identifier new_label = make_unique_identifier(Identifier{"for_loop"});
             return ForStatement{
                 .for_init = std::move(for_stmt.for_init),
                 .condition = std::move(for_stmt.condition),
                 .post = std::move(for_stmt.post),
                 .body = std::make_unique<Statement>(label_statement(*for_stmt.body, &new_label)),
                 .label = new_label
             };
        },
        [](ReturnStatement& ret_stmt) {
            return std::move(ret_stmt);
        },
        [](ExpressionStatement& expr_stmt) {
            return std::move(expr_stmt);
        },
        [](NullStatement&) {
            return NullStatement{};
        },
        [&](IfStatement& if_stmt) {
            return IfStatement{
                .condition = std::move(if_stmt.condition),
                .then_branch = std::make_unique<Statement>(label_statement(*if_stmt.then_branch, current_label)),
                .else_branch = if_stmt.else_branch
                    ? std::make_unique<Statement>(label_statement(*if_stmt.else_branch, current_label))
                    : nullptr
            };
        },
        [&](CompoundStatement& comp_stmt) {
            for (auto& block_item : comp_stmt.block.block_items) {
                if (auto* inner_stmt = std::get_if<Statement>(&block_item)) {
                    *inner_stmt = label_statement(*inner_stmt, current_label);
                }
            }
            return std::move(comp_stmt);
        }
    }, stmt);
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
            declaration_stack.emplace_back();
            resolve_block(comp_stmt.block);
            declaration_stack.pop_back();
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
            declaration_stack.emplace_back();

            auto init = resolve_for_init(*for_stmt.for_init);
            auto cond = resolve_optional_expr(std::move(for_stmt.condition));
            auto post = resolve_optional_expr(std::move(for_stmt.post));
            Statement body = resolve_statement(*for_stmt.body);

            declaration_stack.pop_back();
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
    for (auto& block_item : block.block_items) {
        std::visit(overloaded{
            [this](Statement& statement) {
                statement = resolve_statement(statement);
            },
            [this](Declaration& decl) {
                if (std::holds_alternative<VarDeclaration>(decl)) {
                    auto& var_decl = std::get<VarDeclaration>(decl);
                    // TODO needs to be changed to probably return sth also
                    decl = resolve_variable_declaration(var_decl);
                } else {
                    auto& func_decl = std::get<FuncDeclaration>(decl);
                    if (func_decl.body) throw std::runtime_error("ERROR: SEMANTIC_ANALYSIS: Function body inside a declaration ?");
                    decl = resolve_function_declaration(func_decl);
                }
            }
        }, block_item);
    }
}

Identifier SemanticAnalyser::resolve_param(Identifier& param) {
    if (declaration_stack.back().contains(param.val)) {
        throw std::runtime_error("ERROR: SEMANTIC_ANALYSIS: Duplicate Parameter Declaration");
    }
    Identifier new_name = make_unique_identifier(param);
    declaration_stack.back().insert({param.val, MapEntry{ .name = new_name.val, .has_linkeage = false}});
    return new_name;
}

VarDeclaration SemanticAnalyser::resolve_variable_declaration(VarDeclaration& var_decl) {
    if (declaration_stack.back().contains(var_decl.name.val)) {
        throw std::runtime_error("ERROR: SEMANTIC_ANALYSIS: Duplicate Variable Declaration");
    }
    Identifier unique_name = make_unique_identifier(var_decl.name);
    declaration_stack.back().insert({var_decl.name.val, MapEntry{ .name = unique_name.val, .has_linkeage = false }});

    if (var_decl.init != std::nullopt) {
        var_decl.init = resolve_expression(*var_decl.init);
    }
    return VarDeclaration{ .name = unique_name, .init = std::move(var_decl.init) };
}

FuncDeclaration SemanticAnalyser::resolve_function_declaration(FuncDeclaration& func_decl) {
    // TODO it either returns a value or changes the existing object
    if (declaration_stack.back().contains(func_decl.name.val)) {
        MapEntry& entry = declaration_stack.back().at(func_decl.name.val);
        if (!entry.has_linkeage) {
            throw std::runtime_error("ERROR: SEMANTIC ANALYSIS: function declaration with same name as variable");
        }

    }
    declaration_stack.back().insert({func_decl.name.val, MapEntry{func_decl.name.val, true}});

    // new scope
    declaration_stack.emplace_back();

    std::vector<Identifier> new_params;
    for (auto& param : func_decl.params) {
        new_params.push_back(resolve_param(param));

    }

    std::optional<Block> new_body = std::nullopt;
    if (func_decl.body) {
        // TODO - change resolve_block to return a changed block
        resolve_block(*func_decl.body);
        new_body = std::move(func_decl.body);
    }
    declaration_stack.pop_back();
    return FuncDeclaration{ .name = func_decl.name, .params = new_params, .body = std::move(new_body) };
}

void SemanticAnalyser::AnalyseProgramSemantics(Program& program) {
    temporary_variable_counter = 0;
    declaration_stack.emplace_back();
    for (auto& decl : program.function_declaration) {
        decl = resolve_function_declaration(decl);
    }

    for (auto& item : program.function_declaration) {
        if (item.body) {
            for (auto& block_item : item.body->block_items) {
                if (auto* s = std::get_if<Statement>(&block_item)) {
                    *s = label_statement(*s, nullptr);
                }
            }
        }
    }
}
