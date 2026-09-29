#include "parser.hpp"

void expect(Token expected, Token token) {
    assert(expected == token);
}


const Token& current_token(const std::vector<TokenData>& tokens, size_t cursor) {
    return tokens[cursor].token_type;
}



ConstIntLiteralExpr parse_int_expr(const std::vector<TokenData>& tokens, size_t& cursor) {
    expect(Token::tok_constant, current_token(tokens, cursor)); // warto też sprawdzić typ tokenu!
    ConstIntLiteralExpr result{ .val = std::stoi(tokens[cursor].val) };
    cursor++; // przesunięcie kursora
    return result;
}

Expr parse_expression(const std::vector<TokenData>& tokens, size_t& cursor) {
    ConstIntLiteralExpr int_expr = parse_int_expr(tokens, cursor);
    return Expr{int_expr};
}

Statement parse_statement(const std::vector<TokenData>& tokens, size_t& cursor) {
    expect(Token::tok_ret, current_token(tokens, cursor));
    cursor++;

    Expr expr = parse_expression(tokens, cursor);

    expect(Token::tok_semicolon, current_token(tokens, cursor));
    cursor++;

    return Statement{ReturnStatement{ .return_expr = expr }};
}

Identifier parse_identifier(const std::vector<TokenData>& tokens, size_t& cursor) {
    expect(Token::tok_identifier, current_token(tokens, cursor));
    Identifier result{ .val = tokens[cursor].val };
    cursor++;

    return result;
}


FunctionDefinition parse_function(const std::vector<TokenData>& tokens, size_t& cursor) {
    expect(Token::tok_type, current_token(tokens, cursor));
    cursor++;

    expect(Token::tok_identifier, current_token(tokens, cursor));
    Identifier ident = parse_identifier(tokens, cursor);

    expect(Token::tok_lparen, current_token(tokens, cursor));
    cursor++;

    // here normally it would be arguments but for now only void
    expect(Token::tok_type, current_token(tokens, cursor));
    cursor++;

    expect(Token::tok_rparen, current_token(tokens, cursor));
    cursor++;

    expect(Token::tok_lbrace, current_token(tokens, cursor));
    cursor++;

    Statement statement = parse_statement(tokens, cursor);

    expect(Token::tok_rbrace, current_token(tokens, cursor));
    cursor++;

    return FunctionDefinition{ .function_name = ident, .function_body = statement };
}

Program parse_program(const std::vector<TokenData>& tokens) {
    size_t cursor = 0;
    FunctionDefinition func = parse_function(tokens, cursor);

    assert(cursor == tokens.size());
    return Program{func};
}
