#pragma once
#include <vector>
#include <variant>
#include "parser.hpp"


namespace tacky {



struct IntConstant {
    int val;
};

struct Variable {
    parser::Identifier id;
};

using Value = std::variant<IntConstant, Variable>;

struct RetInstruction {
    Value val;
};
struct UnaryInstruction {
    parser::UnaryOp unary_op;
    Value src;
    Value dst;
};

struct BinaryInstruction {
    parser::BinaryOp binary_op;
    Value src1;
    Value src2;
    Value dst;
};

using Instruction = std::variant<RetInstruction, UnaryInstruction, BinaryInstruction>;

struct FunctionDefinition {
    parser::Identifier id;
    // list of instructions - function body
    std::vector<Instruction> body;

};

struct TackyProgram {
    FunctionDefinition func;
};


class TackyGenerator {
    private:
        int temp_counter;
        Variable make_temporary();


        tacky::Value emit_expression(const parser::Expr& expr, std::vector<Instruction>& instructions);
        void emit_statement(const parser::Statement& stmt, std::vector<Instruction>& instructions);
        FunctionDefinition emit_func(const parser::FunctionDefinition& func_def);
    public:
        TackyProgram emit_tacky(const parser::Program& program);
};


}
