#pragma once

#include <string>
#include <vector>

#include "query/token.hpp"
#include "utils/result.hpp"

namespace graphforge {

class Lexer {
public:
    explicit Lexer(const std::string& source);

    Result<std::vector<Token>> scan_tokens();

private:
    bool is_at_end() const;
    char advance();
    char peek() const;
    char peek_next() const;
    bool match(char expected);

    void add_token(TokenType type);
    void add_token(TokenType type, const PropertyValue& literal);
    void skip_whitespace();
    void skip_line_comment();
    Result<void> scan_string();
    Result<void> scan_number();
    void scan_identifier();

    std::string source_;
    std::vector<Token> tokens_;
    std::size_t start_;
    std::size_t current_;
    int line_;
    int column_;
    int token_column_;
};

} // namespace graphforge

