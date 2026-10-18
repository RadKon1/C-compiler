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
};

using Identifier = parser::Identifier;

struct ImmediateValue {
    // I assume it has to have a value of some sort?
    // so for now int???
    int val;
};

enum class Register {
    AX,
    DX,
    R10,
    R11,
};


// not sure whether these are good but for now they will have to do.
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
    // this naming is probably wrong considering what I am doing right now xD
    Operand left;
    Operand right;
};

struct IdivInstruction {
    Operand operand;
};

struct CDQInstruction {};

struct RetInstruction {};

using Instruction = std::variant<MovInstruction, RetInstruction,
UnaryInstruction, AllocateStackInstruction, CDQInstruction,
IdivInstruction, BinaryInstruction>;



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
        void fix_mov_instructions(std::vector<Instruction>& asm_instructions);

        Operand generate_operands(const tacky::Value& value);
        UnaryOp generate_asm_arithmetic_operators(const parser::UnaryOp& un_op);
        BinaryOp generate_asm_binary_operators(const parser::BinaryOp& bin_op);
        void generate_asm_instructions(const std::vector<tacky::Instruction>& instructions, std::vector<Instruction>& asm_instructions);
        Function generate_func(const tacky::FunctionDefinition& func_def);

    public:
        Program generate_program(const tacky::TackyProgram& program);
};

}
