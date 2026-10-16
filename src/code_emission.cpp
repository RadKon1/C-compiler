#include "code_emission.hpp"
#include "assembly_constructs.hpp"
#include <iterator>
#include <string>
#include <utility>
#include <variant>
#include <algorithm>

using namespace code_emission;
using namespace assembly_gen;

std::string CodeEmitter::emit_operand(const Operand& operand) {
    if (std::holds_alternative<ImmediateValue>(operand)) {
        const ImmediateValue& imm_val = std::get<ImmediateValue>(operand);
        return std::string("$" + std::to_string(imm_val.val));
    }
    else if (std::holds_alternative<Register>(operand)) {
        const Register& reg = std::get<Register>(operand);
        switch (reg) {
            case Register::AX:
                return "%eax";
            case Register::R10:
                return "%r10d";
        }
    }
    else if (std::holds_alternative<Stack>(operand)) {
        const Stack& stack_op = std::get<Stack>(operand);
        return std::to_string(stack_op.value) + "(%rbp)";
    }
    else {
        return "";
    }
}

std::string CodeEmitter::emit_instruction(const Instruction& instruction) {
    if (std::holds_alternative<MovInstruction>(instruction)) {
        const MovInstruction& instr = std::get<MovInstruction>(instruction);
        return "    movl    " + emit_operand(instr.src) + ", " + emit_operand(instr.dst) + "\n";
    }
    else if (std::holds_alternative<RetInstruction>(instruction)) {
        return "    movq    %rbp, %rsp\n    popq    %rbp\n    ret\n";
    }
    else if (std::holds_alternative<UnaryInstruction>(instruction)) {
        const UnaryInstruction& un_instr = std::get<UnaryInstruction>(instruction);
        return "    " + emit_unary(un_instr.op) + "    " + emit_operand(un_instr.operand) + "\n";
    }
    else if (std::holds_alternative<AllocateStackInstruction>(instruction)) {
        const AllocateStackInstruction& stack_instr = std::get<AllocateStackInstruction>(instruction);
        return "    subq    $" + std::to_string(stack_instr.value) + ", %rsp\n";
    }
    else {
        std::unreachable();
        return "";
    }
}

std::string CodeEmitter::emit_unary(const UnaryOp& unary_op) {
    if (unary_op == UnaryOp::Neg) {
        return "negl";
    }
    else if (unary_op == UnaryOp::Not) {
        return "notl";
    } else {
        std::unreachable();
        return "";
    }
}


std::string CodeEmitter::emit_function(const Function& func) {
    std::string func_str = "    .globl _" + func.name.val + "\n_" + func.name.val + ":\n";
    func_str += "    pushq  %rbp\n";
    func_str += "    movq   %rsp, %rbp\n";

    std::for_each(func.instructions.begin(), func.instructions.end(), [this, &func_str](const Instruction& instr){
        func_str += emit_instruction(instr);
    });
    return func_str;
}


std::string CodeEmitter::emit_program(const assembly_gen::Program& program) {
    return emit_function(program.function_definition);
}
