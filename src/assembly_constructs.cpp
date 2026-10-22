#include "assembly_constructs.hpp"
#include "parser.hpp"
#include "tacky.hpp"
#include "overloaded.hpp"
#include <cassert>
#include <variant>
#include <utility>

using namespace assembly_gen;

Operand AssemblyGen::generate_operands(const tacky::Value& value) {
    return std::visit(overloaded{
        [](const tacky::IntConstant& im_val) -> Operand {
            return ImmediateValue{ .val = im_val.val };
        },
        [](const tacky::Variable& var_val) -> Operand {
            return Pseudo{ .id = var_val.id };
        },
    }, value);
}

UnaryOp AssemblyGen::generate_asm_arithmetic_operators(const parser::UnaryOp& un_op) {
    if (un_op == parser::UnaryOp::Complement) {
        return UnaryOp::Not;
    } else if (un_op == parser::UnaryOp::Negate) {
        return UnaryOp::Neg;
    } else {
        assert(false && "Unwanted unary op found");
        std::unreachable();
    }
}

BinaryOp AssemblyGen::generate_asm_binary_operators(const parser::BinaryOp& bin_op) {
    if (bin_op == parser::BinaryOp::Add) {
        return BinaryOp::Add;
    } else if (bin_op == parser::BinaryOp::Subtract) {
        return BinaryOp::Sub;
    } else if (bin_op == parser::BinaryOp::Multiply) {
        return BinaryOp::Mult;
    } else if (bin_op == parser::BinaryOp::BinaryAnd) {
        return BinaryOp::And;
    } else if (bin_op == parser::BinaryOp::BinaryOr) {
        return BinaryOp::Or;
    } else if (bin_op == parser::BinaryOp::Xor) {
        return BinaryOp::Xor;
    } else if (bin_op == parser::BinaryOp::Lshift) {
        return BinaryOp::Sal;
    } else if (bin_op == parser::BinaryOp::Rshift) {
        return BinaryOp::Sar;
    } else {
        assert(false && "unsupervised binary op detected");
        std::unreachable();
    }
}

void AssemblyGen::generate_binary_instructions(const tacky::BinaryInstruction& bin_instr, std::vector<Instruction>& asm_instructions) {
    Operand src1_operand = generate_operands(bin_instr.src1);
    Operand src2_operand = generate_operands(bin_instr.src2);
    Operand dst_operand = generate_operands(bin_instr.dst);
    switch (bin_instr.binary_op) {
        case parser::BinaryOp::Divide: {
            asm_instructions.push_back(MovInstruction{
                .src = src1_operand,
                .dst = Register::AX
            });
            asm_instructions.push_back(CDQInstruction{});
            asm_instructions.push_back(IdivInstruction{
                .operand = src2_operand
            });
            asm_instructions.push_back(MovInstruction{
                .src = Register::AX,
                .dst = dst_operand
            });
            break;
        }
        case parser::BinaryOp::Remainder: {
            asm_instructions.push_back(MovInstruction{
                .src = src1_operand,
                .dst = Register::AX
            });
            asm_instructions.push_back(CDQInstruction{});
            asm_instructions.push_back(IdivInstruction{
                .operand = src2_operand
            });
            asm_instructions.push_back(MovInstruction{
                .src = Register::DX,
                .dst = dst_operand
            });
            break;
        }
        // default covers add, subtract, multiply and bitwise
        default: {
            asm_instructions.push_back(MovInstruction{
                .src = src1_operand,
                .dst = dst_operand
            });
            asm_instructions.push_back(BinaryInstruction{
                .op = generate_asm_binary_operators(bin_instr.binary_op),
                .src = src2_operand,
                .dst = dst_operand
            });
            break;
        }
    }
}

void AssemblyGen::generate_asm_instructions(const std::vector<tacky::Instruction>& instructions, std::vector<Instruction>& asm_instructions) {
    for (auto& instr: instructions) {
        std::visit(overloaded{
            [&](const tacky::RetInstruction& ret_instr) {
                asm_instructions.push_back(MovInstruction{ .src = generate_operands(ret_instr.val), .dst = Register::AX});
                asm_instructions.push_back(RetInstruction{});
            },
            [&](const tacky::UnaryInstruction& un_instr) {
                Operand src_operand = generate_operands(un_instr.src);
                Operand dst_operand = generate_operands(un_instr.dst);
                asm_instructions.push_back(MovInstruction{
                    .src = src_operand,
                    .dst = dst_operand
                });
                asm_instructions.push_back(UnaryInstruction{
                    .op = generate_asm_arithmetic_operators(un_instr.unary_op),
                    .operand = dst_operand
                });
            },
            [&](const tacky::BinaryInstruction& bin_instr) {
                generate_binary_instructions(bin_instr, asm_instructions);
            },
            // TODO: assembly generation for logical operators
            [](const tacky::Copy&)          { assert(false && "Copy not supported in assembly gen yet"); },
            [](const tacky::Jump&)          { assert(false && "Jump not supported in assembly gen yet"); },
            [](const tacky::JumpIfZero&)    { assert(false && "JumpIfZero not supported in assembly gen yet"); },
            [](const tacky::JumpIfNotZero&) { assert(false && "JumpIfNotZero not supported in assembly gen yet"); },
            [](const tacky::Label&)         { assert(false && "Label not supported in assembly gen yet"); },
        }, instr);
    }
}

void AssemblyGen::replace_operand(Operand& operand) {
    if (auto* pseudo = std::get_if<Pseudo>(&operand)) {
        if (identifier_to_offset_map.contains(pseudo->id.val)) {
            operand = Stack{ .value = identifier_to_offset_map[pseudo->id.val]};
        } else {
            stack_offset_counter -= 4;
            identifier_to_offset_map.insert({pseudo->id.val, stack_offset_counter});
            operand = Stack{ .value = stack_offset_counter };
        }
    }
}

void AssemblyGen::replace_pseudoregisters(std::vector<Instruction>& asm_instructions) {
    stack_offset_counter = 0;
    identifier_to_offset_map.clear();
    for (auto& instr : asm_instructions) {
        std::visit(overloaded{
            [this](MovInstruction& mov_instr) {
                replace_operand(mov_instr.src);
                replace_operand(mov_instr.dst);
            },
            [this](UnaryInstruction& un_instr) {
                replace_operand(un_instr.operand);
            },
            [this](BinaryInstruction& bin_instr) {
                replace_operand(bin_instr.src);
                replace_operand(bin_instr.dst);
            },
            [this](IdivInstruction& idiv_instr) {
                replace_operand(idiv_instr.operand);
            },
            // no operands to replace
            [](RetInstruction&) {},
            [](CDQInstruction&) {},
            [](AllocateStackInstruction&) {},
        }, instr);
    }
}

void AssemblyGen::fix_binary_instruction(const BinaryInstruction& bin_instr, std::vector<Instruction>& updated_instructions) {
    if (bin_instr.op == BinaryOp::Add || bin_instr.op == BinaryOp::Sub ||
        bin_instr.op == BinaryOp::And || bin_instr.op == BinaryOp::Or ||
        bin_instr.op == BinaryOp::Xor) {
        if (std::holds_alternative<Stack>(bin_instr.src) && std::holds_alternative<Stack>(bin_instr.dst)) {
            updated_instructions.push_back(MovInstruction{
                .src = bin_instr.src,
                .dst = Register::R10
            });
            updated_instructions.push_back(BinaryInstruction{
                .op = bin_instr.op,
                .src = Register::R10,
                .dst = bin_instr.dst
            });
            return;
        }
    } else if (bin_instr.op == BinaryOp::Mult) {
        // imul can't have a memory address as its destination
        if (std::holds_alternative<Stack>(bin_instr.dst)) {
            updated_instructions.push_back(MovInstruction{
                .src = bin_instr.dst,
                .dst = Register::R11
            });
            updated_instructions.push_back(BinaryInstruction{
                .op = bin_instr.op,
                .src = bin_instr.src,
                .dst = Register::R11
            });
            updated_instructions.push_back(MovInstruction{
                .src = Register::R11,
                .dst = bin_instr.dst
            });
            return;
        }
    } else if (bin_instr.op == BinaryOp::Sal || bin_instr.op == BinaryOp::Sar) {
        if (std::holds_alternative<Stack>(bin_instr.src)) {
            updated_instructions.push_back(MovInstruction{
                .src = bin_instr.src,
                .dst = Register::CX
            });
            updated_instructions.push_back(BinaryInstruction{
                .op = bin_instr.op,
                .src = Register::CL,
                .dst = bin_instr.dst
            });
            return;
        }
    }
    // no fix needed
    updated_instructions.push_back(bin_instr);
}

void AssemblyGen::fix_instructions(std::vector<Instruction>& asm_instructions) {
    std::vector<Instruction> updated_instructions{};
    for (auto& instr : asm_instructions) {
        std::visit(overloaded{
            [&](MovInstruction& mov_instr) {
                if (std::holds_alternative<Stack>(mov_instr.src) &&
                    std::holds_alternative<Stack>(mov_instr.dst)) {
                    Stack& stack_oper = std::get<Stack>(mov_instr.dst);

                    Instruction bonus_instruction = MovInstruction{ .src = Register::R10, .dst = stack_oper};
                    mov_instr.dst = Register::R10;

                    updated_instructions.push_back(mov_instr);
                    updated_instructions.push_back(bonus_instruction);
                } else {
                    updated_instructions.push_back(mov_instr);
                }
            },
            [&](IdivInstruction& idiv_instr) {
                if (std::holds_alternative<ImmediateValue>(idiv_instr.operand)) {
                    // we fix instructions
                    updated_instructions.push_back(MovInstruction{
                        .src = idiv_instr.operand,
                        .dst = Register::R10
                    });
                    updated_instructions.push_back(IdivInstruction{
                        .operand = Register::R10
                    });
                } else {
                    updated_instructions.push_back(idiv_instr);
                }
            },
            [&](BinaryInstruction& bin_instr) {
                fix_binary_instruction(bin_instr, updated_instructions);
            },
            // nothing to fix
            [&](RetInstruction& ret_instr) { updated_instructions.push_back(ret_instr); },
            [&](UnaryInstruction& un_instr) { updated_instructions.push_back(un_instr); },
            [&](CDQInstruction& cdq_instr) { updated_instructions.push_back(cdq_instr); },
            [&](AllocateStackInstruction& stack_instr) { updated_instructions.push_back(stack_instr); },
        }, instr);
    }
    asm_instructions = std::move(updated_instructions);
}


Function AssemblyGen::generate_func(const tacky::FunctionDefinition& func_def) {
    std::vector<Instruction> asm_instructions;

    generate_asm_instructions(func_def.body, asm_instructions);
    replace_pseudoregisters(asm_instructions);
    asm_instructions.insert(asm_instructions.begin(), AllocateStackInstruction{ .value = (-1)*stack_offset_counter });
    fix_instructions(asm_instructions);
    Function func = { .name = func_def.id, .instructions = std::move(asm_instructions)};
    return func;
}

Program AssemblyGen::generate_program(const tacky::TackyProgram& program) {
    return Program{ .function_definition = generate_func(program.func) };
}
