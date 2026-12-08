#pragma once
#include <unordered_map>
#include "parser.hpp"

inline int temporary_variable_counter;

class SemanticAnalyser {
    private:
        // in order -> user_set_name, auto_gen_name, flag if is in scope
        std::vector<std::unordered_map<std::string, std::string>> variable_stack;
        parser::Declaration resolve_declaration(parser::Declaration& declaration);
        std::optional<parser::Expr> resolve_optional_expr(std::optional<parser::Expr> expr);
        std::variant<parser::InitDecl, parser::InitExpr> resolve_for_init(std::variant<parser::InitDecl, parser::InitExpr>& for_init);
        parser::Expr resolve_expression(parser::Expr& expr);
        parser::Statement annotate(parser::Statement& statement, parser::Identifier* label);
        parser::Statement label_statement(parser::Statement& statement, parser::Identifier* current_label);
        parser::Statement resolve_statement(parser::Statement& statement);
        void resolve_block(parser::Block& block);
    public:
        explicit SemanticAnalyser() = default;
        void AnalyseProgramSemantics(parser::Program& program);
};
