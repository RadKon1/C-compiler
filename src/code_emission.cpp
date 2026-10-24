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

std::string CodeEmitter::emit_register(const Register& reg, OperandSize size) {
    bool one_byte = (size == OperandSize::OneByte);
    switch (reg) {
        case Register::AX:
            return one_byte ? "%al" : "%eax";
        case Register::R10:
            return one_byte ? "%r10b" : "%r10d";
        case Register::CX:
            return one_byte ? "%cl" : "%ecx";
        case Register::DX:
            return one_byte ? "%dl" : "%edx";
        case Register::R11:
            return one_byte ? "%r11b" : "%r11d";
    }
    std::unreachable();
}

std::string CodeEmitter::emit_operand(const Operand& operand, OperandSize size) {
    return std::visit(overloaded{
        [](const ImmediateValue& imm_val) {
            return "$" + std::to_string(imm_val.val);
        },
        [this, size](const Register& reg) {
            return emit_register(reg, size);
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

std::string CodeEmitter::emit_cond_code(ConditionalCode cond_code) {
    switch (cond_code) {
        case ConditionalCode::E:
            return "e";
        case ConditionalCode::NE:
            return "ne";
        case ConditionalCode::G:
            return "g";
        case ConditionalCode::GE:
            return "ge";
        case ConditionalCode::L:
            return "l";
        case ConditionalCode::LE:
            return "le";
    }
    std::unreachable();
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
            bool is_shift = bin_instr.op == BinaryOp::Sal || bin_instr.op == BinaryOp::Sar;
            OperandSize op_size = (is_shift) ? OperandSize::OneByte : OperandSize::FourBytes;
            return "    " + emit_binary(bin_instr.op) + "   " + emit_operand(bin_instr.src, op_size) + ", " + emit_operand(bin_instr.dst) + "\n";
        },
        [this](const IdivInstruction& idiv_instr) {
            return "    idivl   " + emit_operand(idiv_instr.operand) + "\n";
        },
        [](const CDQInstruction&) -> std::string {
            return "    cdq\n";
        },
        [this](const CmpInstruction& cmp_instr) {
            return "    cmpl    " + emit_operand(cmp_instr.src) + ", " + emit_operand(cmp_instr.dst) + "\n";
        },
        [](const JmpInstruction& jmp_instr) {
            return "    jmp     L" + jmp_instr.id.val + "\n";
        },
        [this](const JmpCCInstr& jmpcc_instr) {
            return "    j" + emit_cond_code(jmpcc_instr.cond_code) + "    L" + jmpcc_instr.id.val + "\n";
        },
        [this](const SetCCInstr& setcc_instr) {
            return "    set" + emit_cond_code(setcc_instr.cond_code) + "    " + emit_operand(setcc_instr.operand, OperandSize::OneByte) + "\n";
        },
        [](const LabelInstruction& lbl_instr) {
            return "L" + lbl_instr.id.val + ":\n";
        }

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
