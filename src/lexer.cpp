#include "lexer.hpp"
#include <stdexcept>
#include <iostream>


bool is_unary_token(Token token) {
    return (token == Token::tok_tilde || token == Token::tok_hyphen ||
        token == Token::tok_not);
}

Lexer::Lexer(const char *src) noexcept : start_tok(src), current_tok(src), line_number(0), line_start(src) {};
void Lexer::add_token(Token type, std::string value) {
    tokens.push_back(TokenData(type, value, Location(line_number, current_tok - line_start)));
}

void Lexer::handle_identifier() {
    const char *str_start = current_tok;
    while (isalnum(*current_tok) || *current_tok == '_') current_tok++;

    std::string result = std::string(str_start, current_tok);
    if (result == "int" || result == "void") {
        add_token(Token::tok_type, result);
    } else if (result == "return") {
        add_token(Token::tok_ret, result);
    } else if (result == "if") {
        add_token(Token::tok_if, result);
    } else if (result == "else") {
        add_token(Token::tok_else, result);
    } else if (result == "do") {
        add_token(Token::tok_do, result);
    } else if (result == "while") {
        add_token(Token::tok_while, result);
    } else if (result == "for") {
        add_token(Token::tok_for, result);
    } else if (result == "break") {
        add_token(Token::tok_break, result);
    } else if (result == "continue") {
        add_token(Token::tok_continue, result);
    } else {
        add_token(Token::tok_identifier, result);
    }
}

void Lexer::print_tokens() {
    for (auto token : tokens) {
        std::cout << to_string(token.token_type) << std::endl;
    }
}
std::vector<TokenData> Lexer::lex() {
    while (*current_tok != '\0') {
        switch (*current_tok) {
            case ' ':
                break;
            case '(':
                add_token(Token::tok_lparen, "(");
                break;
            case ')':
                add_token(Token::tok_rparen, ")");
                break;
            case '{':
                add_token(Token::tok_lbrace, "{");
                break;
            case '}':
                add_token(Token::tok_rbrace, "}");
                break;
            case ';':
                add_token(Token::tok_semicolon, ";");
                break;
            case '~':
                add_token(Token::tok_tilde, "~");
                break;
            case ',':
                add_token(Token::tok_comma, ",");
            case '&':
                if (*(current_tok + 1) == '&') {
                    add_token(Token::tok_double_ampersand, "&&");
                    current_tok++;
                } else {
                    add_token(Token::tok_ampersand, "&");
                }
                break;
            case '|':
                if (*(current_tok + 1) == '|') {
                    add_token(Token::tok_double_pipe, "||");
                    current_tok++;
                } else {
                    add_token(Token::tok_pipe, "|");
                }
                break;
            case '^':
                add_token(Token::tok_hat, "^");
                break;
            case '<':
                if (*(current_tok + 1) == '<') {
                    add_token(Token::tok_left_shift, "<<");
                    current_tok++;
                } else if (*(current_tok + 1) == '=') {
                    add_token(Token::tok_less_than_eq, "<=");
                    current_tok++;
                } else {
                    add_token(Token::tok_less_than, "<");
                }
                break;
            case '>':
                if (*(current_tok + 1) == '>') {
                    add_token(Token::tok_right_shift, ">>");
                    current_tok++;
                } else if (*(current_tok + 1) == '=') {
                    add_token(Token::tok_greater_than_eq, ">=");
                    current_tok++;
                } else {
                    add_token(Token::tok_greater_than, ">");
                }
                break;
            case '!':
                if (*(current_tok + 1) == '=') {
                    add_token(Token::tok_not_equal_to, "!=");
                    current_tok++;
                } else {
                    add_token(Token::tok_not, "!");
                }
                break;
            case '=':
                if (*(current_tok + 1) == '=') {
                    add_token(Token::tok_equal_to, "==");
                    current_tok++;
                } else {
                    add_token(Token::tok_assign, "=");
                }
                break;
            case '-': {
                if (*(current_tok + 1) == '-') {
                    add_token(Token::tok_double_hyphen, "--");
                    current_tok++;
                } else {
                    add_token(Token::tok_hyphen, "-");
                }
                break;
            }
            case '+': {
                if (*(current_tok + 1) == '+') {
                    add_token(Token::tok_double_plus, "++");
                    current_tok++;
                } else {
                    add_token(Token::tok_plus, "+");
                }
                break;
            }
            case '*':
                add_token(Token::tok_asterisk, "*");
                break;
            case '/':
                add_token(Token::tok_forw_slash, "/");
                break;
            case '%':
                add_token(Token::tok_percent_sign, "%");
                break;
            case '?':
                add_token(Token::tok_question_mark, "?");
                break;
            case ':':
                add_token(Token::tok_colon, ":");
                break;
            case '\n':
                line_number++;
                line_start = current_tok+1;
                break;
            default:
                if (isdigit(*current_tok)) {
                    const char *str_start = current_tok;
                    while (isdigit(*current_tok)) ++current_tok;
                    // a constant must end at a word boundary, e.g. "123abc" is invalid
                    if (isalpha(*current_tok) || *current_tok == '_') {
                        std::cout << "token that caused the error: " << *current_tok << std::endl;
                        throw std::logic_error("error: unknown token");
                    }
                    add_token(Token::tok_constant, std::string(str_start, current_tok));
                    continue;
                } else if (isalpha(*current_tok) || *current_tok == '_') {
                    handle_identifier();
                    continue;
                } else {
                    std::cout << "token that caused the error: " << *current_tok << std::endl;
                    throw std::logic_error("error: unknown token");
                    return tokens;
                }
        }
        current_tok++;
    }
    return tokens;
}
