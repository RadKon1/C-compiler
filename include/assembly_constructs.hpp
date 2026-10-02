#pragma once
#include <variant>
#include <vector>
#include "parser.hpp"

namespace assembly_gen {

using Identifier = parser::Identifier;

struct ImmediateValue {
    // I assume it has to have a value of some sort?
    // so for now int???
    int val;
};

enum class Register {
    EAX,
};

using Operand = std::variant<ImmediateValue, Register>;



struct MovInstruction {
    Operand src;
    Operand dst;
};
struct RetInstruction {};
using Instruction = std::variant<MovInstruction, RetInstruction>;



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
