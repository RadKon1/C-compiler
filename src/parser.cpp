#include <iostream>
#include "parser.hpp"
#include "lexer.hpp"
#include <memory>

constexpr bool DEBUG = false;

using namespace parser;

const TokenData& Parser::current() const {
    return m_tokens[cursor];
}
const TokenData& Parser::advance() {
    return m_tokens[cursor++];
}
const TokenData& Parser::expect(Token expected) {
    if (DEBUG) {
        std::cout << "current: " << static_cast<int>(current().token_type) << ", expected: " << static_cast<int>(expected) << std::endl;
    }
    assert(current().token_type == expected);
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
            token == Token::tok_double_ampersand || token == Token::tok_double_pipe;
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
        PrecedenceLevel prec = precedence(current().token_type);
        BinaryOp bin_op = parse_binary_op();
        Expr right = parse_expression(prec + 1);
        left = BinaryExpr{ .op = bin_op,
            .expr_l = std::make_unique<Expr>(std::move(left)),
            .expr_r = std::make_unique<Expr>(std::move(right))
        };
    }
    return left;
}

Expr Parser::parse_factor() {
    if (current().token_type == Token::tok_constant) {
        return parse_int_expr();
    } else if (is_unary_token(current().token_type)) {
        return parse_unary_expr();
    } else if (current().token_type == Token::tok_lparen) {
        expect(Token::tok_lparen);
        Expr expression = parse_expression(0);
        expect(Token::tok_rparen);
        return expression;
    } else {
        std::cerr << "Syntax error: " << std::endl;
        assert(false);
        std::unreachable();
    }
}

Statement Parser::parse_statement() {
    expect(Token::tok_ret);

    Expr expr = parse_expression(0);

    expect(Token::tok_semicolon);

    return Statement{ReturnStatement{ .return_expr = std::move(expr) }};
}

Identifier Parser::parse_identifier() {
    TokenData expected_token = expect(Token::tok_identifier);
    return Identifier{ .val = expected_token.val };
}


FunctionDefinition Parser::parse_function() {
    expect(Token::tok_type);

    Identifier ident = parse_identifier();

    expect(Token::tok_lparen);

    // here normally it would be arguments but for now only void
    expect(Token::tok_type);

    expect(Token::tok_rparen);

    expect(Token::tok_lbrace);

    Statement statement = parse_statement();

    expect(Token::tok_rbrace);

    return FunctionDefinition{ .function_name = ident, .function_body = std::move(statement) };
}

Program Parser::parse_program() {
    FunctionDefinition func = parse_function();

    assert(cursor == m_tokens.size());
    return Program { .func = std::move(func) };
}
