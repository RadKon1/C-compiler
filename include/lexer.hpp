#pragma once
#include <vector>
#include <string>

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
    tok_tilde,
    tok_hyphen,
    tok_double_hyphen,
    tok_plus,
    tok_double_plus,
    tok_asterisk,
    tok_forw_slash,
    tok_percent_sign,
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
