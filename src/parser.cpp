#include <cstddef>
#include <iostream>
#include "parser.hpp"
#include <memory>
#include <optional>
#include <stdexcept>
#include <cassert>
#include <string>

constexpr bool DEBUG = false;

using namespace parser;

const TokenData& Parser::current() const {
    if (cursor < m_tokens.size()) {
        return m_tokens[cursor];
    } else {
        throw std::runtime_error("Runtime error - out of bounds");
    }

}
const TokenData& Parser::advance() {
    return m_tokens[cursor++];
}
const TokenData& Parser::expect(Token expected) {
    if (DEBUG) {
        std::cout << "current: " << static_cast<int>(current().token_type) << ", expected: " << static_cast<int>(expected) << std::endl;
    }
    if (current().token_type != expected) {
        throw std::runtime_error("Syntax error: expected " + std::string(to_string(expected)) +
                                 ", got '" + current().val + "'");
    }
    return advance();
}

PrecedenceLevel Parser::precedence(Token token) {
    switch (token) {
        case Token::tok_plus:
            return 45;
        case Token::tok_hyphen:
            return 45;
        case Token::tok_asterisk:
            return 50;
        case Token::tok_forw_slash:
            return 50;
        case Token::tok_percent_sign:
            return 50;
        case Token::tok_left_shift:
            return 40;
        case Token::tok_right_shift:
            return 40;
        case Token::tok_ampersand:
            return 25;
        case Token::tok_hat:
            return 20;
        case Token::tok_pipe:
            return 15;
        case Token::tok_less_than:
            return 35;
        case Token::tok_less_than_eq:
            return 35;
        case Token::tok_greater_than:
            return 35;
        case Token::tok_greater_than_eq:
            return 35;
        case Token::tok_equal_to:
            return 30;
        case Token::tok_not_equal_to:
            return 30;
        case Token::tok_double_ampersand:
            return 10;
        case Token::tok_double_pipe:
            return 5;
        case Token::tok_question_mark:
            return 3;
        case Token::tok_assign:
            return 1;
        default:
            assert(false && "token is not a binary operator");
            std::unreachable();
    }
}

bool is_binary_op(Token token) {
    return token == Token::tok_plus || token == Token::tok_hyphen ||
            token == Token::tok_forw_slash || token == Token::tok_percent_sign ||
            token == Token::tok_asterisk || token == Token::tok_ampersand ||
            token == Token::tok_pipe || token == Token::tok_hat ||
            token == Token::tok_left_shift || token == Token::tok_right_shift ||
            token == Token::tok_less_than || token == Token::tok_less_than_eq ||
            token == Token::tok_greater_than || token == Token::tok_greater_than_eq ||
            token == Token::tok_equal_to || token == Token::tok_not_equal_to ||
            token == Token::tok_double_ampersand || token == Token::tok_double_pipe ||
            token == Token::tok_assign || token == Token::tok_question_mark;
}

ConstIntLiteralExpr Parser::parse_int_expr() {
    TokenData expected_token = expect(Token::tok_constant);
    return ConstIntLiteralExpr{ .val = std::stoi(expected_token.val) };
}

UnaryOp Parser::parse_unary_op() {
    switch (current().token_type) {
        case Token::tok_tilde:
            expect(Token::tok_tilde);
            return UnaryOp::Complement;
        case Token::tok_hyphen:
            expect(Token::tok_hyphen);
            return UnaryOp::Negate;
        case Token::tok_not:
            expect(Token::tok_not);
            return UnaryOp::Not;
        default:
           assert(false && "Unary token not possible");
            std::unreachable();
    }
}

BinaryOp Parser::parse_binary_op() {
    switch (current().token_type) {
        case Token::tok_plus:
            expect(Token::tok_plus);
            return BinaryOp::Add;
        case Token::tok_hyphen:
            expect(Token::tok_hyphen);
            return BinaryOp::Subtract;
        case Token::tok_asterisk:
            expect(Token::tok_asterisk);
            return BinaryOp::Multiply;
        case Token::tok_forw_slash:
            expect(Token::tok_forw_slash);
            return BinaryOp::Divide;
        case Token::tok_percent_sign:
            expect(Token::tok_percent_sign);
            return BinaryOp::Remainder;
        case Token::tok_ampersand:
            expect(Token::tok_ampersand);
            return BinaryOp::BinaryAnd;
        case Token::tok_pipe:
            expect(Token::tok_pipe);
            return BinaryOp::BinaryOr;
        case Token::tok_hat:
            expect(Token::tok_hat);
            return BinaryOp::Xor;
        case Token::tok_left_shift:
            expect(Token::tok_left_shift);
            return BinaryOp::Lshift;
        case Token::tok_right_shift:
            expect(Token::tok_right_shift);
            return BinaryOp::Rshift;
        case Token::tok_less_than:
            expect(Token::tok_less_than);
            return BinaryOp::LessThan;
        case Token::tok_less_than_eq:
            expect(Token::tok_less_than_eq);
            return BinaryOp::LessOrEqual;
        case Token::tok_greater_than:
            expect(Token::tok_greater_than);
            return BinaryOp::GreaterThan;
        case Token::tok_greater_than_eq:
            expect(Token::tok_greater_than_eq);
            return BinaryOp::GreaterOrEqual;
        case Token::tok_equal_to:
            expect(Token::tok_equal_to);
            return BinaryOp::Equal;
        case Token::tok_not_equal_to:
            expect(Token::tok_not_equal_to);
            return BinaryOp::NotEqual;
        case Token::tok_double_ampersand:
            expect(Token::tok_double_ampersand);
            return BinaryOp::And;
        case Token::tok_double_pipe:
            expect(Token::tok_double_pipe);
            return BinaryOp::Or;
        default:
            assert(false && "Binary token not possible");
            std::unreachable();
    }
}



UnaryExpr Parser::parse_unary_expr() {
    UnaryOp un_op = parse_unary_op();
    return UnaryExpr{ .op = un_op, .expr = std::make_unique<Expr>(parse_factor()) };
}

Expr Parser::parse_expression(PrecedenceLevel min_precedence) {
    Expr left = parse_factor();
    while ((is_binary_op(current().token_type) &&
        (precedence(current().token_type) >= min_precedence))) {
        if (current().token_type == Token::tok_assign) {
            PrecedenceLevel prec = precedence(current().token_type);
            expect(Token::tok_assign);
            Expr right = parse_expression(prec);
            left = AssignmentExpr{
                .lvalue = std::make_unique<Expr>(std::move(left)),
                .rvalue = std::make_unique<Expr>(std::move(right))
            };
        } else if (current().token_type == Token::tok_question_mark) {
            PrecedenceLevel prec = precedence(current().token_type);
            expect(Token::tok_question_mark);
            Expr middle = parse_expression(0);
            expect(Token::tok_colon);
            Expr right = parse_expression(prec);
            left = ConditionalExpr{
                .condition = std::make_unique<Expr>(std::move(left)),
                .left = std::make_unique<Expr>(std::move(middle)),
                .right = std::make_unique<Expr>(std::move(right))};
        } else {
            PrecedenceLevel prec = precedence(current().token_type);
            BinaryOp bin_op = parse_binary_op();
            Expr right = parse_expression(prec + 1);
            left = BinaryExpr{ .op = bin_op,
                .expr_l = std::make_unique<Expr>(std::move(left)),
                .expr_r = std::make_unique<Expr>(std::move(right))
            };
        }
    }
    return left;
}

std::vector<Expr> Parser::parse_argument_list() {
    std::vector<Expr> arg_list;

    if (current().token_type == Token::tok_rparen) {
        return arg_list;
    }

    Expr expr = parse_expression(0);
    arg_list.push_back(std::move(expr));
    while (current().token_type == Token::tok_comma) {
        expect(Token::tok_comma);
        Expr expr = parse_expression(0);
        arg_list.push_back(std::move(expr));
    }
    return arg_list;
}

Expr Parser::parse_factor() {
    if (current().token_type == Token::tok_constant) {
        return parse_int_expr();
    } else if (current().token_type == Token::tok_identifier) {
        Identifier id = parse_identifier();
        if (current().token_type == Token::tok_lparen) {
            expect(Token::tok_lparen);
            std::vector<Expr> arg_list = parse_argument_list();
            expect(Token::tok_rparen);
            return FunctionCall{ .name = id, .args = std::move(arg_list) };
        } else {
            return VarExpr{ .id = id };
        }

    } else if (is_unary_token(current().token_type)) {
        return parse_unary_expr();
    } else if (current().token_type == Token::tok_lparen) {
        expect(Token::tok_lparen);
        Expr expression = parse_expression(0);
        expect(Token::tok_rparen);
        return expression;
    } else {
        throw std::runtime_error("Syntax error: expected expression, got '" + current().val + "'");
    }
}

std::variant<InitDecl, InitExpr> Parser::parse_for_init() {
    if (current().token_type == Token::tok_type) {
        // handle InitDecl
        VarDeclaration dcl = std::get<VarDeclaration>(std::move(parse_declaration()));
        return InitDecl{ .decl = std::move(dcl) };

    } else {
        // handle InitExpr
        auto expr = parse_optional_expression(Token::tok_semicolon);
        expect(Token::tok_semicolon);
        return InitExpr{ .expr = std::move(expr) };
    }
}

std::optional<Expr> Parser::parse_optional_expression(Token terminator) {
    if (current().token_type == terminator) {
        return std::nullopt;
    }
    return parse_expression(0);
}

Statement Parser::parse_statement() {
    if (current().token_type == Token::tok_ret) {
        expect(Token::tok_ret);

        Expr expr = parse_expression(0);

        expect(Token::tok_semicolon);

        return Statement{ReturnStatement{ .return_expr = std::move(expr) }};
    } else if (current().token_type == Token::tok_semicolon) {
        expect(Token::tok_semicolon);
        return NullStatement{};
    } else if (current().token_type == Token::tok_if) {
        expect(Token::tok_if);

        expect(Token::tok_lparen);
        Expr condition = parse_expression(0);
        expect(Token::tok_rparen);

        Statement then_stmt = parse_statement();

        std::unique_ptr<Statement> else_stmt = nullptr;
        if (current().token_type == Token::tok_else) {
            expect(Token::tok_else);
            else_stmt = std::make_unique<Statement>(parse_statement());
        }
        return IfStatement{
            .condition = std::move(condition),
            .then_branch = std::make_unique<Statement>(std::move(then_stmt)),
            .else_branch = std::move(else_stmt)};
    } else if (current().token_type == Token::tok_lbrace) {
        expect(Token::tok_lbrace);
        Block block = parse_block();
        expect(Token::tok_rbrace);
        return CompoundStatement{ .block = std::move(block) };
    } else if (current().token_type == Token::tok_break) {
        expect(Token::tok_break);
        auto id = Identifier{ .val = ""};
        expect(Token::tok_semicolon);
        return BreakStatement{.label = id};
    } else if (current().token_type == Token::tok_continue) {
        expect(Token::tok_continue);
        auto id = Identifier{ .val = ""};
        expect(Token::tok_semicolon);
        return ContinueStatement{.label = id};
    } else if (current().token_type == Token::tok_while) {
        expect(Token::tok_while);
        expect(Token::tok_lparen);
        Expr cond = parse_expression(0);
        expect(Token::tok_rparen);
        Statement bd = parse_statement();
        auto id = Identifier{ .val = ""};
        return WhileStatement{
            .condition = std::move(cond),
            .body = std::make_unique<Statement>(std::move(bd)),
            .label = id
        };
    } else if (current().token_type == Token::tok_do) {
        expect(Token::tok_do);
        Statement bd = parse_statement();
        expect(Token::tok_while);
        expect(Token::tok_lparen);
        Expr cond = parse_expression(0);
        expect(Token::tok_rparen);
        auto id = Identifier{ .val = ""};
        expect(Token::tok_semicolon);
        return DoWhileStatement{
            .body = std::make_unique<Statement>(std::move(bd)),
            .condition = std::move(cond),
            .label = id
        };
    } else if (current().token_type == Token::tok_for) {
        expect(Token::tok_for);
        expect(Token::tok_lparen);
        /* this "eats" a semicolon on it's own */
        auto for_init = parse_for_init();
        auto cond = parse_optional_expression(Token::tok_semicolon);
        expect(Token::tok_semicolon);
        auto post = parse_optional_expression(Token::tok_rparen);
        expect(Token::tok_rparen);
        Statement bd = parse_statement();
        auto id = Identifier{ .val = ""};
        return ForStatement{
            .for_init = std::make_unique<std::variant<InitDecl, InitExpr>>(std::move(for_init)),
            .condition = std::move(cond),
            .post = std::move(post),
            .body = std::make_unique<Statement>(std::move(bd)),
            .label = id
        };
    } else {
        // here the case of <exp> ";"
        Expr expr = parse_expression(0);
        expect(Token::tok_semicolon);
        return  ExpressionStatement{ .expression = std::move(expr) };
    }

}


std::vector<Identifier> Parser::parse_func_param_list() {
    std::vector<Identifier> params;
    if (current().val == "void") {
        expect(Token::tok_type);
    } else {
        expect(Token::tok_type);
        Identifier id = parse_identifier();
        params.push_back(id);
        while (current().token_type == Token::tok_semicolon) {
            expect(Token::tok_comma);
            expect(Token::tok_type);
            Identifier id = parse_identifier();
            params.push_back(id);
        }
    }
    return params;
}

Declaration Parser::parse_declaration() {
    expect(Token::tok_type);
    Identifier ident = parse_identifier();

    if (current().token_type == Token::tok_lparen) {
        expect(Token::tok_lparen);
        std::vector<Identifier> func_params = parse_func_param_list();
         expect(Token::tok_rparen);

         std::optional<Block> opt_body = std::nullopt;
         if (current().token_type == Token::tok_lbrace) {
            expect(Token::tok_lbrace);
            opt_body = parse_block();
            expect(Token::tok_rbrace);
         } else {
             expect(Token::tok_semicolon);
         }
        return FuncDeclaration{ .name = ident, .params = std::move(func_params), .body = std::move(opt_body) };
    } else {
        std::optional<Expr> init;
        if (current().token_type == Token::tok_assign) {
            expect(Token::tok_assign);
            init = parse_expression(0);
        }
        expect(Token::tok_semicolon);
        return VarDeclaration{ .name = ident, .init = std::move(init)};
    }


}

Identifier Parser::parse_identifier() {
    TokenData expected_token = expect(Token::tok_identifier);
    return Identifier{ .val = expected_token.val };
}

BlockItem Parser::parse_block_item() {
    if (current().token_type == Token::tok_type && current().val == "int") {
        return parse_declaration();
    } else {
        return parse_statement();
    }
}

Block Parser::parse_block() {
    Block block;
    while (current().token_type != Token::tok_rbrace) {
        BlockItem next_block_item = parse_block_item();
        block.block_items.push_back(std::move(next_block_item));
    }
    return block;
}

FuncDeclaration Parser::parse_function() {
    expect(Token::tok_type);

    Identifier ident = parse_identifier();

    std::vector<Identifier> params;

    expect(Token::tok_lparen);

    // here we do the whoel thing with collecting parameters
    // TODO

    expect(Token::tok_type);

    expect(Token::tok_rparen);

    std::optional<Block> function_block = std::nullopt;
    if (current().token_type == Token::tok_lbrace) {
        expect(Token::tok_lbrace);

        Block function_block = parse_block();

        expect(Token::tok_rbrace);
    }

    return FuncDeclaration{ .name = ident, .params = params, .body = std::move(function_block)};

}

Program Parser::parse_program() {
    std::vector<FuncDeclaration> functions;
    while (cursor < m_tokens.size()) {
        Declaration decl = parse_declaration();
        if (std::holds_alternative<FuncDeclaration>(decl)) {
            functions.push_back(std::get<FuncDeclaration>(std::move(decl)));
        } else {
            throw std::runtime_error("No global variables in this compiler yet!!!");
        }
    }
    return Program { .function_declaration = std::move(functions) };
}
