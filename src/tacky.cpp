#include "tacky.hpp"
#include "parser.hpp"

using namespace tacky;
FunctionDefinition TackyGenerator::emit_func(const parser::FunctionDefinition& func_def) {
    std::vector<Instruction> instructions;

    return FunctionDefinition{.id = func_def.function_name };
}

TackyProgram TackyGenerator::emit_tacky(const parser::Program& program) {
    return TackyProgram { .func = emit_func(program.func)}
}
