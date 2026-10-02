#include "assembly_constructs.hpp"

using namespace assembly_gen;

void AssemblyGen::emit(Instruction instr) {
    m_instructions.push_back(instr);
}

void AssemblyGen::generate_instructions(const parser::Statement& ast_instruction) {
    const auto& ret_stmt = std::get<parser::ReturnStatement>(ast_instruction);

    const auto& int_expr = std::get<parser::ConstIntLiteralExpr>(ret_stmt.return_expr);

    int constant_value = int_expr.val;

    emit(MovInstruction{ .src = ImmediateValue{ .val = constant_value }, .dst = Register::EAX });
    emit(RetInstruction{});
}

Function AssemblyGen::generate_func(const parser::FunctionDefinition& func_def) {
    generate_instructions(func_def.function_body);
    Function func = { .name = func_def.function_name, .instructions = std::move(m_instructions) };
    m_instructions.clear();
    return func;
}

Program AssemblyGen::generate_program(const parser::Program& ast_prog) {
    return Program{ .function_definition = generate_func(ast_prog.func) };
}
