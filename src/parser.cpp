#include <iostream>
#include "parser.hpp"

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

Expr Parser::parse_expression() {
    ConstIntLiteralExpr int_expr = parse_int_expr();
    return Expr{int_expr};
}

Statement Parser::parse_statement() {
    expect(Token::tok_ret);

    Expr expr = parse_expression();

    expect(Token::tok_semicolon);

    return Statement{ReturnStatement{ .return_expr = expr }};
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

    return FunctionDefinition{ .function_name = ident, .function_body = statement };
}

Program Parser::parse_program() {
    FunctionDefinition func = parse_function();

    assert(cursor == m_tokens.size());
    return Program{func};
}
