#include "assembly_constructs.hpp"
#include "parser.hpp"
#include "tacky.hpp"
#include <variant>
#include <utility>

using namespace assembly_gen;

Operand AssemblyGen::generate_operands(const tacky::Value& value) {
    if (std::holds_alternative<tacky::IntConstant>(value)) {
        auto& im_val = std::get<tacky::IntConstant>(value);
        return ImmediateValue{ .val = im_val.val };
    } else if (std::holds_alternative<tacky::Variable>(value)) {
        auto& var_val = std::get<tacky::Variable>(value);
        return Pseudo{ .id = var_val.id };
    } else {
        assert(false && "unsupervised operand detected");
        std::unreachable();
    }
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
    } else if (bin_op == parser::BinaryOp::And) {
        return BinaryOp::And;
    } else if (bin_op == parser::BinaryOp::Or) {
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

void AssemblyGen::generate_asm_instructions(const std::vector<tacky::Instruction>& instructions, std::vector<Instruction>& asm_instructions) {
    for (auto& instr: instructions) {
        if (std::holds_alternative<tacky::RetInstruction>(instr)) {
            auto& ret_instr = std::get<tacky::RetInstruction>(instr);
            asm_instructions.push_back(MovInstruction{ .src = generate_operands(ret_instr.val), .dst = Register::AX});
            asm_instructions.push_back(RetInstruction{});
        } else if (std::holds_alternative<tacky::UnaryInstruction>(instr)) {
            auto& un_instr = std::get<tacky::UnaryInstruction>(instr);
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
        } else if (std::holds_alternative<tacky::BinaryInstruction>(instr)) {
            auto& bin_instr = std::get<tacky::BinaryInstruction>(instr);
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
        } else {
            assert(false && "Unwated instruction found");
            std::unreachable();
        }
    }
}

void AssemblyGen::replace_operand(Operand& operand) {
    if (std::holds_alternative<Pseudo>(operand)) {
        Pseudo& pseudo = std::get<Pseudo>(operand);
        if (identifier_to_offset_map.contains(pseudo.id.val)) {
            operand = Stack{ .value = identifier_to_offset_map[pseudo.id.val]};
        } else {
            stack_offset_counter -= 4;
            identifier_to_offset_map.insert({pseudo.id.val, stack_offset_counter});
            operand = Stack{ .value = stack_offset_counter };
        }
    }
}

void AssemblyGen::replace_pseudoregisters(std::vector<Instruction>& asm_instructions) {
    stack_offset_counter = 0;
    identifier_to_offset_map.clear();
    for (auto& instr : asm_instructions) {
        if (std::holds_alternative<MovInstruction>(instr)) {
            auto& mov_instr = std::get<MovInstruction>(instr);
            replace_operand(mov_instr.src);
            replace_operand(mov_instr.dst);
        } else if (std::holds_alternative<UnaryInstruction>(instr)){
            auto& un_instr = std::get<UnaryInstruction>(instr);
            replace_operand(un_instr.operand);
        } else if (std::holds_alternative<BinaryInstruction>(instr)) {
            auto& bin_instr = std::get<BinaryInstruction>(instr);
            replace_operand(bin_instr.src);
            replace_operand(bin_instr.dst);
        } else if (std::holds_alternative<IdivInstruction>(instr)) {
            auto& idiv_instr = std::get<IdivInstruction>(instr);
            replace_operand(idiv_instr.operand);
        }
    }
}

void AssemblyGen::fix_instructions(std::vector<Instruction>& asm_instructions) {
    std::vector<Instruction> updated_instructions{};
    for (auto& instr : asm_instructions) {
        if (std::holds_alternative<MovInstruction>(instr)) {
            auto& mov_instr = std::get<MovInstruction>(instr);
            if (std::holds_alternative<Stack>(mov_instr.src) &&
                std::holds_alternative<Stack>(mov_instr.dst)) {
                Stack& stack_oper = std::get<Stack>(mov_instr.dst);

                Instruction bonus_instruction = MovInstruction{ .src = Register::R10, .dst = stack_oper};
                mov_instr.dst = Register::R10;

                updated_instructions.push_back(instr);
                updated_instructions.push_back(bonus_instruction);
            } else {
                updated_instructions.push_back(instr);
            }
        } else if (std::holds_alternative<IdivInstruction>(instr)) {
            auto& idiv_instr = std::get<IdivInstruction>(instr);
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
                updated_instructions.push_back(instr);
            }
        } else if (std::holds_alternative<BinaryInstruction>(instr)) {
            auto& bin_instr = std::get<BinaryInstruction>(instr);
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
                } else {
                    updated_instructions.push_back(instr);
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
                } else {
                    updated_instructions.push_back(instr);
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
                } else {
                    updated_instructions.push_back(instr);
                }
            } else {
                updated_instructions.push_back(instr);
            }
        } else {
            updated_instructions.push_back(instr);
        }
    }
    asm_instructions = std::move(updated_instructions);
}


Function AssemblyGen::generate_func(const tacky::FunctionDefinition& func_def) {
    std::vector<Instruction> asm_instructions;
    // the value has to be sth which I don't have yet... so for now 0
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
