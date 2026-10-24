#pragma once
#include <variant>
#include <vector>
#include <unordered_map>
#include "parser.hpp"
#include "tacky.hpp"

namespace assembly_gen {

enum class UnaryOp {
    Neg,
    Not,
};

enum class BinaryOp {
    Add,
    Sub,
    Mult,
    And,
    Or,
    Xor,
    Sal,
    Sar,
};

using Identifier = parser::Identifier;

struct ImmediateValue {
    int val;
};

enum class Register {
    AX,
    DX,
    CX,
    CL,
    R10,
    R11,
};

enum class ConditionalCode {
    E,
    NE,
    G,
    GE,
    L,
    LE,
};

struct Pseudo {
    Identifier id;
};

struct Stack {
    int value;
};

using Operand = std::variant<ImmediateValue, Register, Pseudo, Stack>;



struct MovInstruction {
    Operand src;
    Operand dst;
};
struct UnaryInstruction {
    UnaryOp op;
    Operand operand;
};

struct AllocateStackInstruction {
    int value;
};

struct BinaryInstruction {
    BinaryOp op;
    Operand src;
    Operand dst;
};

struct IdivInstruction {
    Operand operand;
};

struct CDQInstruction {};

struct RetInstruction {};

struct CmpInstruction {
    // not sure whether here l, r would be better
    Operand src;
    Operand dst;
};

struct JmpInstruction {
    Identifier id;
};

struct JmpCCInstr {
    ConditionalCode cond_code;
    Identifier id;
};

struct SetCCInstr {
    ConditionalCode cond_code;
    Operand operand;
};

struct LabelInstruction {
    Identifier id;
};

using Instruction = std::variant<MovInstruction, RetInstruction,
UnaryInstruction, AllocateStackInstruction, CDQInstruction,
IdivInstruction, BinaryInstruction, CmpInstruction,
JmpInstruction, JmpCCInstr, SetCCInstr, LabelInstruction>;



struct Function {
    Identifier name;
    std::vector<Instruction> instructions;
};

struct Program {
    Function function_definition;
};


class AssemblyGen {
    private:
        std::unordered_map<std::string, int> identifier_to_offset_map;
        int stack_offset_counter;

        void replace_pseudoregisters(std::vector<Instruction>& asm_instructions);
        void replace_operand(Operand& operand);
        void fix_binary_instruction(const BinaryInstruction& bin_instr, std::vector<Instruction>& updated_instructions);
        void fix_cmp_instructions(const CmpInstruction& cmp_instr, std::vector<Instruction>& updated_instructions);
        void fix_instructions(std::vector<Instruction>& asm_instructions);

        Operand generate_operands(const tacky::Value& value);
        UnaryOp generate_asm_arithmetic_operators(const parser::UnaryOp& un_op);
        BinaryOp generate_asm_binary_operators(const parser::BinaryOp& bin_op);
        ConditionalCode generate_conditional_code(const parser::BinaryOp& bin_op);
        void generate_binary_instructions(const tacky::BinaryInstruction& bin_instr, std::vector<Instruction>& asm_instructions);
        void generate_asm_instructions(const std::vector<tacky::Instruction>& instructions, std::vector<Instruction>& asm_instructions);
        Function generate_func(const tacky::FunctionDefinition& func_def);

    public:
        Program generate_program(const tacky::TackyProgram& program);
};

}
