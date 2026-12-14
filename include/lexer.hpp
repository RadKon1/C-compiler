#pragma once
#include <vector>
#include <string>
#include <string_view>

enum class Token {
    tok_type,
    tok_identifier,
    tok_lparen,
    tok_rparen,
    tok_lbrace,
    tok_rbrace,
    tok_ret,
    tok_constant,
    tok_semicolon,

    // unary and binary operators, increment/decrement
    tok_tilde,
    tok_hyphen,
    tok_double_hyphen,
    tok_plus,
    tok_double_plus,
    tok_asterisk,
    tok_forw_slash,
    tok_percent_sign,

    // bitwise operators and comparators
    tok_ampersand,
    tok_double_ampersand,
    tok_pipe,
    tok_double_pipe,
    tok_hat, // xor thingy
    tok_less_than,
    tok_left_shift,
    tok_less_than_eq,
    tok_greater_than,
    tok_greater_than_eq,
    tok_right_shift,
    tok_not,
    tok_assign,
    tok_equal_to,
    tok_not_equal_to,

    // conditionals
    tok_if,
    tok_else,
    tok_question_mark,
    tok_colon,

    // keywords loops
    tok_do,
    tok_while,
    tok_for,
    tok_break,
    tok_continue,

    // functions
    tok_comma,
};

bool is_unary_token(Token token);

constexpr std::string_view to_string(Token token) noexcept {
    switch (token) {
        case Token::tok_type:              return "tok_type";
        case Token::tok_identifier:        return "tok_identifier";
        case Token::tok_lparen:            return "tok_lparen";
        case Token::tok_rparen:            return "tok_rparen";
        case Token::tok_lbrace:            return "tok_lbrace";
        case Token::tok_rbrace:            return "tok_rbrace";
        case Token::tok_ret:               return "tok_ret";
        case Token::tok_constant:          return "tok_constant";
        case Token::tok_semicolon:         return "tok_semicolon";
        case Token::tok_tilde:             return "tok_tilde";
        case Token::tok_hyphen:            return "tok_hyphen";
        case Token::tok_double_hyphen:     return "tok_double_hyphen";
        case Token::tok_plus:              return "tok_plus";
        case Token::tok_double_plus:       return "tok_double_plus";
        case Token::tok_asterisk:          return "tok_asterisk";
        case Token::tok_forw_slash:        return "tok_forw_slash";
        case Token::tok_percent_sign:      return "tok_percent_sign";
        case Token::tok_ampersand:         return "tok_ampersand";
        case Token::tok_double_ampersand:  return "tok_double_ampersand";
        case Token::tok_pipe:              return "tok_pipe";
        case Token::tok_double_pipe:       return "tok_double_pipe";
        case Token::tok_hat:               return "tok_hat";
        case Token::tok_less_than:         return "tok_less_than";
        case Token::tok_left_shift:        return "tok_left_shift";
        case Token::tok_less_than_eq:      return "tok_less_than_eq";
        case Token::tok_greater_than:      return "tok_greater_than";
        case Token::tok_greater_than_eq:   return "tok_greater_than_eq";
        case Token::tok_right_shift:       return "tok_right_shift";
        case Token::tok_not:               return "tok_not";
        case Token::tok_assign:            return "tok_assign";
        case Token::tok_equal_to:          return "tok_equal_to";
        case Token::tok_not_equal_to:      return "tok_not_equal_to";
        case Token::tok_if:                return "tok_if";
        case Token::tok_else:              return "tok_else";
        case Token::tok_question_mark:     return "tok_question_mark";
        case Token::tok_colon:             return "tok_colon";
        case Token::tok_do:                return "tok_do";
        case Token::tok_while:             return "tok_while";
        case Token::tok_for:               return "tok_for";
        case Token::tok_break:             return "tok_break";
        case Token::tok_continue:          return "tok_continue";
        case Token::tok_comma:             return "tok_comma";
    }
    return "unknown_token";
}

struct Location {
    size_t line;
    size_t col;
    Location(size_t l, size_t c) : line(l), col(c) {}
};

struct TokenData {
    Token token_type;
    std::string val;
    Location location;
    TokenData(Token type, std::string value, Location loc) : token_type(type), val(value), location(loc) {}
};

class Lexer {
    private:
    const char* start_tok;
    const char* current_tok;
    const char *line_start;
    std::vector<TokenData> tokens;
    size_t line_number;
    void handle_identifier();
    public:
    explicit Lexer(const char *src) noexcept;
    std::vector<TokenData> lex();
    void add_token(Token type, std::string value);
    void print_tokens();
};
