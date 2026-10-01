#include "code_emission.hpp"
#include <string>
#include <variant>
#include <algorithm>

using namespace code_emission;

std::string CodeEmitter::emit_operand(const Operand& operand) {
    if (std::holds_alternative<ImmediateValue>(operand)) {
        const ImmediateValue& imm_val = std::get<ImmediateValue>(operand);
        return std::string("$" + std::to_string(imm_val.val));
        // here return the value
    }
    else if (std::holds_alternative<Register>(operand)) {
        const Register& reg = std::get<Register>(operand);
        switch (reg) {
            case Register::EAX:
                return "%eax";
        }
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
        return "    ret\n";
    }
    else {
        return "";
    }
}


std::string CodeEmitter::emit_function(const Function& func) {
    std::string func_str = "    .globl _" + func.name.val + "\n_" + func.name.val + ":\n";
    std::for_each(func.instructions.begin(), func.instructions.end(), [this, &func_str](const Instruction& instr){
        func_str += emit_instruction(instr);
    });
    return func_str;
}


std::string CodeEmitter::emit_program(const assembly_gen::Program& program) {
    return emit_function(program.function_definition);
}
