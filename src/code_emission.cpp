#include "code_emission.hpp"
#include "assembly_constructs.hpp"
#include "overloaded.hpp"
#include <cassert>
#include <string>
#include <utility>
#include <variant>
#include <algorithm>

using namespace code_emission;
using namespace assembly_gen;

std::string CodeEmitter::emit_register(const Register& reg) {
    switch (reg) {
        case Register::AX:
            return "%eax";
        case Register::R10:
            return "%r10d";
        case Register::CX:
            return "%ecx";
        case Register::CL:
            return "%cl";
        case Register::DX:
            return "%edx";
        case Register::R11:
            return "%r11d";
    }
    std::unreachable();
}

std::string CodeEmitter::emit_operand(const Operand& operand) {
    return std::visit(overloaded{
        [](const ImmediateValue& imm_val) {
            return "$" + std::to_string(imm_val.val);
        },
        [this](const Register& reg) {
            return emit_register(reg);
        },
        [](const Stack& stack_op) {
            return std::to_string(stack_op.value) + "(%rbp)";
        },
        [](const Pseudo&) -> std::string {
            assert(false && "pseudo register survived until code emission");
            std::unreachable();
        },
    }, operand);
}

std::string CodeEmitter::emit_instruction(const Instruction& instruction) {
    return std::visit(overloaded{
        [this](const MovInstruction& instr) {
            return "    movl    " + emit_operand(instr.src) + ", " + emit_operand(instr.dst) + "\n";
        },
        [](const RetInstruction&) -> std::string {
            return "    movq    %rbp, %rsp\n    popq    %rbp\n    ret\n";
        },
        [this](const UnaryInstruction& un_instr) {
            return "    " + emit_unary(un_instr.op) + "    " + emit_operand(un_instr.operand) + "\n";
        },
        [](const AllocateStackInstruction& stack_instr) {
            return "    subq    $" + std::to_string(stack_instr.value) + ", %rsp\n";
        },
        [this](const BinaryInstruction& bin_instr) {
            return "    " + emit_binary(bin_instr.op) + "   " + emit_operand(bin_instr.src) + ", " + emit_operand(bin_instr.dst) + "\n";
        },
        [this](const IdivInstruction& idiv_instr) {
            return "    idivl   " + emit_operand(idiv_instr.operand) + "\n";
        },
        [](const CDQInstruction&) -> std::string {
            return "    cdq\n";
        },
    }, instruction);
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

std::string CodeEmitter::emit_binary(const BinaryOp& binary_op) {
    if (binary_op == BinaryOp::Add) {
        return "addl";
    } else if (binary_op == BinaryOp::Sub) {
        return "subl";
    } else if (binary_op == BinaryOp::Mult) {
        return "imull";
    } else if (binary_op == BinaryOp::And) {
        return "andl";
    } else if (binary_op == BinaryOp::Or) {
        return "orl";
    } else if (binary_op == BinaryOp::Xor) {
        return "xorl";
    } else if (binary_op == BinaryOp::Sal) {
        return "sall";
    } else if (binary_op == BinaryOp::Sar) {
        return "sarl";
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
