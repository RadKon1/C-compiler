#pragma once
#include "assembly_constructs.hpp"

using namespace assembly_gen;
namespace code_emission {
class CodeEmitter {
    private:
        std::string program_str;
        std::string emit_unary(const UnaryOp& unary_op);
        std::string emit_binary(const BinaryOp& binary_op);
        std::string emit_function(const Function& func);
        std::string emit_instruction(const Instruction& instruction);
        std::string emit_operand(const Operand& operand);
        std::string emit_register(const Register& reg);

    public:
        std::string emit_program(const assembly_gen::Program& program);
};
}

// todo - bitwise operators...
