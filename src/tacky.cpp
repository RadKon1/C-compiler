#include "tacky.hpp"
#include "parser.hpp"
#include <variant>

using namespace tacky;

Variable TackyGenerator::make_temporary() {
    std::string name = "tmp." + std::to_string(temp_counter);
    temp_counter++;
    return Variable{ .id = parser::Identifier{ .val = name }};
}

Value TackyGenerator::emit_expression(const parser::Expr& expr, std::vector<Instruction>& instructions) {
    if (std::holds_alternative<parser::UnaryExpr>(expr)) {
        const auto& un_expr = std::get<parser::UnaryExpr>(expr);
        Value sorc = emit_expression(*un_expr.expr, instructions);
        Value dest = make_temporary();
        instructions.push_back(UnaryInstruction{ .unary_op = un_expr.op, .src = sorc, .dst = dest});
        return dest;

    } else if (std::holds_alternative<parser::ConstIntLiteralExpr>(expr)) {
        const auto& int_expr = std::get<parser::ConstIntLiteralExpr>(expr);
        return IntConstant{ .val = int_expr.val };
    }
    else if (std::holds_alternative<parser::BinaryExpr>(expr)) {
        const auto& bin_expr = std::get<parser::BinaryExpr>(expr);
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
    } else {
        assert(false && "cannot handle such expression - unknown");
        std::abort();
    }
}


void TackyGenerator::emit_statement(const parser::Statement& stmt, std::vector<Instruction>& instructions) {
    if (std::holds_alternative<parser::ReturnStatement>(stmt)) {
        const auto& ret_stmt = std::get<parser::ReturnStatement>(stmt);
        Value value = emit_expression(ret_stmt.return_expr, instructions);

        instructions.push_back(RetInstruction{ .val = value });
    } else {
        assert(false && "Unsupervised statement found");
    }

}

FunctionDefinition TackyGenerator::emit_func(const parser::FunctionDefinition& func_def) {
    std::vector<Instruction> instructions{};
    emit_statement(func_def.function_body, instructions);

    return FunctionDefinition{.id = func_def.function_name, .body = std::move(instructions)};
}

TackyProgram TackyGenerator::emit_tacky(const parser::Program& program) {
    temp_counter = 0;
    label_counter = 0;
    return TackyProgram { .func = emit_func(program.func)};
}
