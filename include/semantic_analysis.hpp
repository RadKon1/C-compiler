#pragma once
#include <unordered_map>
#include "parser.hpp"

inline int temporary_variable_counter;

class SemanticAnalyser {
    private:
        std::unordered_map<std::string, std::string> variable_map;
        parser::Declaration resolve_declaration(parser::Declaration& declaration);
        parser::Expr resolve_expression(parser::Expr& expr);
        parser::Statement resolve_statement(parser::Statement& statement);
    public:
        explicit SemanticAnalyser() = default;
        void AnalyseProgramSemantics(parser::Program& program);
};
