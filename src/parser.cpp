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
    // for debug purposes...
    if (DEBUG) {
        std::cout << "current: " << static_cast<int>(current().token_type) << ", expected: " << static_cast<int>(expected) << std::endl;
    }
    assert(current().token_type == expected);
    return advance();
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
        default:
            // dont' know how to handle it xD
            assert(false);
    }
}

UnaryExpr Parser::parse_unary_expr() {
    UnaryOp un_op = parse_unary_op();
    return UnaryExpr{ .op = un_op, .expr = std::make_unique<Expr>(parse_expression()) };
}

Expr Parser::parse_expression() {
    if (current().token_type == Token::tok_lparen) {
        expect(Token::tok_lparen);
        Expr expression = parse_expression();
        expect(Token::tok_rparen);
        return expression;
    } else if (is_unary_token(current().token_type)) {
        return parse_unary_expr();
    } else if (current().token_type == Token::tok_constant) {
        return parse_int_expr();
    } else {
        // later on add line shit
        std::cerr << "Syntax error: " << std::endl;
        assert(false);
    }
}

Statement Parser::parse_statement() {
    expect(Token::tok_ret);

    Expr expr = parse_expression();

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
