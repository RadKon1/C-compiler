#pragma once
#include <variant>
#include <vector>
#include "parser.hpp"

namespace assembly_gen {

enum class UnaryOp {
    Neg,
    Not,
};

using Identifier = parser::Identifier;

struct ImmediateValue {
    // I assume it has to have a value of some sort?
    // so for now int???
    int val;
};

enum class Register {
    AX,
    R10,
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

struct RetInstruction {};
using Instruction = std::variant<MovInstruction, RetInstruction, UnaryInstruction>;



struct Function {
    Identifier name;
    std::vector<Instruction> instructions;
};

struct Program {
    Function function_definition;
};


class AssemblyGen {
    private:
        std::vector<Instruction> m_instructions;

        void emit(Instruction instr);
        Function generate_func(const parser::FunctionDefinition& func_def);
        void generate_instructions(const parser::Statement& ast_instruction);
    public:
        Program generate_program(const parser::Program& ast_prog);
};

}
