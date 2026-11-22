#pragma once
#include <unordered_map>
#include "parser.hpp"

inline int temporary_variable_counter;

class SemanticAnalyser {
    private:
        // in order -> user_set_name, auto_gen_name, flag if is in scope
        std::vector<std::unordered_map<std::string, std::string>> variable_stack;
        parser::Declaration resolve_declaration(parser::Declaration& declaration);
        parser::Expr resolve_expression(parser::Expr& expr);
        parser::Statement resolve_statement(parser::Statement& statement);
        void resolve_block(parser::Block& block);
    public:
        explicit SemanticAnalyser() = default;
        void AnalyseProgramSemantics(parser::Program& program);
};
