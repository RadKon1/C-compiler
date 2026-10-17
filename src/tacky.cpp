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
    return TackyProgram { .func = emit_func(program.func)};
}
