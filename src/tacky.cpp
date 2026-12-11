#include "tacky.hpp"
#include "parser.hpp"
#include "overloaded.hpp"
#include <variant>

using namespace tacky;

Variable TackyGenerator::make_temporary() {
    std::string name = "tmp." + std::to_string(temp_counter);
    temp_counter++;
    return Variable{ .id = parser::Identifier{ .val = name }};
}

Value TackyGenerator::emit_binary_expression(const parser::BinaryExpr& bin_expr, std::vector<Instruction>& instructions) {
    if (bin_expr.op == parser::BinaryOp::And) {
        // let's assume the expression is sth like:
        // l_v && r_v
        auto and_false_label = parser::Identifier{"and_false" + std::to_string(label_counter)};
        label_counter++;
        auto and_end_label = parser::Identifier{"and_end" + std::to_string(label_counter)};
        label_counter++;
        Value l_v = emit_expression(*bin_expr.expr_l, instructions);
        instructions.push_back(JumpIfZero{
            .condition = l_v,
            .target = and_false_label
        });

        Value r_v = emit_expression(*bin_expr.expr_r, instructions);
        instructions.push_back(JumpIfZero{
            .condition = r_v,
            .target = and_false_label
        });

        Value result = make_temporary();
        instructions.push_back(Copy{ .src = IntConstant{1}, .dst = result });
        instructions.push_back(Jump{ .target = and_end_label });
        instructions.push_back(Label{.id = and_false_label });
        instructions.push_back(Copy{ .src = IntConstant{0}, .dst = result });
        instructions.push_back(Label{ .id = and_end_label });

        return result;
    }
    if (bin_expr.op == parser::BinaryOp::Or) {
        auto or_not_false_label = parser::Identifier{"or_not_false" + std::to_string(label_counter)};
        label_counter++;
        auto or_end_label = parser::Identifier{"or_end" + std::to_string(label_counter)};
        label_counter++;
        Value l_v = emit_expression(*bin_expr.expr_l, instructions);
        instructions.push_back(JumpIfNotZero{
            .condition = l_v,
            .target = or_not_false_label
        });

        Value r_v = emit_expression(*bin_expr.expr_r, instructions);
        instructions.push_back(JumpIfNotZero{
            .condition = r_v,
            .target = or_not_false_label
        });

        Value result = make_temporary();
        instructions.push_back(Copy{ .src = IntConstant{0}, .dst = result });
        instructions.push_back(Jump{ .target = or_end_label });
        instructions.push_back(Label{.id = or_not_false_label });
        instructions.push_back(Copy{ .src = IntConstant{1}, .dst = result });
        instructions.push_back(Label{ .id = or_end_label });

        return result;
    }
    Value val1 = emit_expression(*bin_expr.expr_l, instructions);
    Value val2 = emit_expression(*bin_expr.expr_r, instructions);
    Value dest = make_temporary();
    instructions.push_back(BinaryInstruction{ .binary_op = bin_expr.op, .src1 = val1, .src2 = val2, .dst = dest });
    return dest;
}

Value TackyGenerator::emit_expression(const parser::Expr& expr, std::vector<Instruction>& instructions) {
    return std::visit<Value>(overloaded{
        [&](const parser::UnaryExpr& un_expr) -> Value {
            Value sorc = emit_expression(*un_expr.expr, instructions);
            Value dest = make_temporary();
            instructions.push_back(UnaryInstruction{ .unary_op = un_expr.op, .src = sorc, .dst = dest});
            return dest;
        },
        [](const parser::ConstIntLiteralExpr& int_expr) -> Value {
            return IntConstant{ .val = int_expr.val };
        },
        [&](const parser::BinaryExpr& bin_expr) -> Value {
            return emit_binary_expression(bin_expr, instructions);
        },
        [](const parser::VarExpr& var_expr) {
            return Variable{ .id = var_expr.id };
        },
        [&](const parser::AssignmentExpr& as_expr) {
            const auto& var_expr = std::get<parser::VarExpr>(*as_expr.lvalue);
            auto var = Variable{ .id = var_expr.id };
            auto result = emit_expression(*as_expr.rvalue, instructions);
            instructions.push_back(Copy{ .src = result, .dst = var });
            return var;
        },
        [&](const parser::ConditionalExpr& cond_expr) -> Value {
            auto e2_label = parser::Identifier{"cond_e2" + std::to_string(label_counter)};
            label_counter++;
            auto end_label = parser::Identifier{"cond_end" + std::to_string(label_counter)};
            label_counter++;
            Value result = make_temporary();

            auto c = emit_expression(*cond_expr.condition, instructions);
            instructions.push_back(JumpIfZero{ .condition = c, .target = e2_label });

            auto v1 = emit_expression(*cond_expr.left, instructions);
            instructions.push_back(Copy{ .src = v1, .dst = result });
            instructions.push_back(Jump{ .target = end_label });
            instructions.push_back(Label{ .id = e2_label });

            auto v2 = emit_expression(*cond_expr.right, instructions);
            instructions.push_back(Copy{ .src = v2, .dst = result });
            instructions.push_back(Label{ .id = end_label });
            return result;
        }
    }, expr);
}

static parser::Identifier break_label(const parser::Identifier& l)    { return {"break_" + l.val}; }
static parser::Identifier continue_label(const parser::Identifier& l) { return {"continue_" + l.val}; }

void TackyGenerator::emit_statement(const parser::Statement& stmt, std::vector<Instruction>& instructions) {
    std::visit(overloaded{
        [&](const parser::ReturnStatement& ret_stmt) {
            Value value = emit_expression(ret_stmt.return_expr, instructions);
            instructions.push_back(RetInstruction{ .val = value });
        },
        [&](const parser::ExpressionStatement& expr_stmt) {
            // evaluate for side effects (e.g. assignment), the result is discarded
            emit_expression(expr_stmt.expression, instructions);
        },
        [](const parser::NullStatement&) {
        },
        [&](const parser::IfStatement& if_stmt) {
            auto else_label = parser::Identifier{"if_else" + std::to_string(label_counter)};
            label_counter++;
            auto end_label = parser::Identifier{"if_end" + std::to_string(label_counter)};
            label_counter++;

            auto cond = emit_expression(if_stmt.condition, instructions);
            if (!if_stmt.else_branch) {
                instructions.push_back(JumpIfZero{ .condition = cond, .target = end_label });
                emit_statement(*if_stmt.then_branch, instructions);
                instructions.push_back(Label{ .id = end_label });
                return;
            }
            instructions.push_back(JumpIfZero{ .condition = cond, .target = else_label });
            emit_statement(*if_stmt.then_branch, instructions);
            instructions.push_back(Jump{ .target = end_label });
            instructions.push_back(Label{ .id = else_label });
            emit_statement(*if_stmt.else_branch, instructions);
            instructions.push_back(Label{ .id = end_label });
        },
        [&](const parser::CompoundStatement& comp_stmt) {
            emit_block(comp_stmt.block, instructions);
        },
        [&](const parser::BreakStatement& break_stmt) {
            instructions.push_back(Jump{ .target = break_label(break_stmt.label) });
        },
        [&](const parser::ContinueStatement& continue_stmt) {
            instructions.push_back(Jump{ .target = continue_label(continue_stmt.label) });
        },
        [&](const parser::WhileStatement& while_stmt) {
            instructions.push_back(Label{ .id = continue_label(while_stmt.label)});
            Value v = emit_expression(while_stmt.condition, instructions);
            instructions.push_back(JumpIfZero{ .condition = v, .target = break_label(while_stmt.label)});
            emit_statement(*while_stmt.body, instructions);
            instructions.push_back(Jump{ .target = continue_label(while_stmt.label)});
            instructions.push_back(Label{ .id = break_label(while_stmt.label) });
        },
        [&](const parser::DoWhileStatement& do_while_stmt) {
            auto start = parser::Identifier{"do_while_start" + std::to_string(label_counter++)};
            instructions.push_back(Label{ .id = start });
            emit_statement(*do_while_stmt.body, instructions);
            instructions.push_back(Label{ .id = continue_label(do_while_stmt.label) });
            Value v = emit_expression(do_while_stmt.condition, instructions);
            instructions.push_back(JumpIfNotZero{ .condition = v, .target = start });
            instructions.push_back(Label{ .id = break_label(do_while_stmt.label) });
        },
        [&](const parser::ForStatement& for_stmt) {
            // here firstly emit for init
            auto start_label = parser::Identifier{"for_start" + std::to_string(label_counter++)};

            if (for_stmt.for_init) {
                emit_for_init(*for_stmt.for_init, instructions);
            }
            instructions.push_back(Label{ .id = start_label });

            if (for_stmt.condition) {
                Value v = emit_expression(*for_stmt.condition, instructions);
                instructions.push_back(JumpIfZero{.condition = v, .target = break_label(for_stmt.label)});
            } else {
                // purposefully to see that it's 1
                instructions.push_back(JumpIfZero{.condition = IntConstant{ .val = 1 }, .target = break_label(for_stmt.label)});
            }

            emit_statement(*for_stmt.body, instructions);
            instructions.push_back(Label{ .id = continue_label(for_stmt.label)});

            if (for_stmt.post) {
                emit_expression(*for_stmt.post, instructions);
            }

            instructions.push_back(Jump{ .target = start_label });
            instructions.push_back(Label{ .id = break_label(for_stmt.label) });
        }
    }, stmt);
}


void TackyGenerator::emit_for_init(const std::variant<parser::InitDecl, parser::InitExpr> &for_init, std::vector<Instruction>& instructions) {
    if (std::holds_alternative<parser::InitDecl>(for_init)) {
        auto& init_decl = std::get<parser::InitDecl>(for_init);
        emit_declaration(init_decl.decl, instructions);
    } else {
        auto& init_expr = std::get<parser::InitExpr>(for_init);
        if (init_expr.expr) {
            emit_expression(*init_expr.expr, instructions);
        }
    }
}
void TackyGenerator::emit_declaration(const parser::Declaration& decl, std::vector<Instruction>& instructions) {
    if (decl.init != std::nullopt) {
        Value init = emit_expression(*decl.init, instructions);
        instructions.push_back(Copy{ .src = init, .dst = Variable{decl.id} });
    }
}

void TackyGenerator::emit_block(const parser::Block& block, std::vector<Instruction>& instructions) {
    for (const auto& block_item : block.block_items) {
        std::visit(overloaded{
            [&](const parser::Statement& stmt) {
                emit_statement(stmt, instructions);
            },
            [&](const parser::Declaration& decl) {
                emit_declaration(decl, instructions);
            }
        }, block_item);
    }
}
FunctionDefinition TackyGenerator::emit_func(const parser::Function& func_def) {
    std::vector<Instruction> instructions{};
    emit_block(func_def.body, instructions);
    // here as suggested we add a ret 0 instruction to go with C standard for main instruction
    // this of course will be changed later on
    instructions.push_back(RetInstruction{ .val = IntConstant{0} });
    return FunctionDefinition{.id = func_def.function_name, .body = std::move(instructions)};
}

TackyProgram TackyGenerator::emit_tacky(const parser::Program& program) {
    label_counter = 0;
    return TackyProgram { .func = emit_func(program.func_definition)};
}
