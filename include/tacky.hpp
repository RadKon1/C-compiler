#pragma once
#include <vector>
#include <variant>
#include "parser.hpp"
#include "semantic_analysis.hpp"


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

struct Label {
    parser::Identifier id;
};

struct JumpIfNotZero {
    Value condition;
    parser::Identifier target;
};

struct JumpIfZero {
    Value condition;
    parser::Identifier target;
};

struct Jump {
    parser::Identifier target;
};

struct Copy {
    Value src;
    Value dst;
};

using Instruction = std::variant<RetInstruction, UnaryInstruction, BinaryInstruction,
Copy, Jump, JumpIfZero, JumpIfNotZero, Label>;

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
        int temp_counter = temporary_variable_counter;
        int label_counter;
        Variable make_temporary();


        tacky::Value emit_binary_expression(const parser::BinaryExpr& bin_expr, std::vector<Instruction>& instructions);
        tacky::Value emit_expression(const parser::Expr& expr, std::vector<Instruction>& instructions);
        void emit_for_init(const std::variant<parser::InitDecl, parser::InitExpr> &for_init, std::vector<Instruction>& instructions);
        void emit_statement(const parser::Statement& stmt, std::vector<Instruction>& instructions);
        void emit_declaration(const parser::Declaration& decl, std::vector<Instruction>& instructions);
        void emit_block(const parser::Block& block, std::vector<Instruction>& instructions);
        FunctionDefinition emit_func(const parser::Function& func_def);
    public:
        TackyProgram emit_tacky(const parser::Program& program);
};


}
