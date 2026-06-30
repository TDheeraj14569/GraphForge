#include "query/lexer.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>
#include <unordered_map>

namespace graphforge {

namespace {

std::string uppercase(const std::string& text) {
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); ++i) {
        result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
    }
    return result;
}

const std::unordered_map<std::string, TokenType>& keywords() {
    static std::unordered_map<std::string, TokenType> map;
    if (map.empty()) {
        map["CREATE"] = TokenType::CREATE;
        map["MATCH"] = TokenType::MATCH;
        map["RETURN"] = TokenType::RETURN;
        map["WHERE"] = TokenType::WHERE;
        map["DELETE"] = TokenType::DELETE;
        map["SET"] = TokenType::SET;
        map["SHOW"] = TokenType::SHOW;
        map["SAVE"] = TokenType::SAVE;
        map["LOAD"] = TokenType::LOAD;
        map["CLEAR"] = TokenType::CLEAR;
        map["HELP"] = TokenType::HELP;
        map["EXIT"] = TokenType::EXIT;
        map["QUIT"] = TokenType::QUIT;
        map["BFS"] = TokenType::BFS;
        map["DFS"] = TokenType::DFS;
        map["SHORTEST_PATH"] = TokenType::SHORTEST_PATH;
        map["PAGERANK"] = TokenType::PAGERANK;
        map["FROM"] = TokenType::FROM;
        map["TO"] = TokenType::TO;
        map["MAX_DEPTH"] = TokenType::MAX_DEPTH;
        map["ITERATIONS"] = TokenType::ITERATIONS;
        map["DAMPING"] = TokenType::DAMPING;
        map["WEIGHT"] = TokenType::WEIGHT;
        map["NODES"] = TokenType::NODES;
        map["EDGES"] = TokenType::EDGES;
        map["STATS"] = TokenType::STATS;
        map["AND"] = TokenType::AND;
        map["OR"] = TokenType::OR;
        map["NOT"] = TokenType::NOT;
        map["TRUE"] = TokenType::TRUE;
        map["FALSE"] = TokenType::FALSE;
    }
    return map;
}

} // namespace

Lexer::Lexer(const std::string& source)
    : source_(source), tokens_(), start_(0), current_(0), line_(1), column_(1), token_column_(1) {}

Result<std::vector<Token>> Lexer::scan_tokens() {
    while (!is_at_end()) {
        skip_whitespace();
        start_ = current_;
        token_column_ = column_;
        if (is_at_end()) {
            break;
        }

        char c = advance();
        switch (c) {
            case '(':
                add_token(TokenType::LEFT_PAREN);
                break;
            case ')':
                add_token(TokenType::RIGHT_PAREN);
                break;
            case '[':
                add_token(TokenType::LEFT_BRACKET);
                break;
            case ']':
                add_token(TokenType::RIGHT_BRACKET);
                break;
            case '{':
                add_token(TokenType::LEFT_BRACE);
                break;
            case '}':
                add_token(TokenType::RIGHT_BRACE);
                break;
            case ':':
                add_token(TokenType::COLON);
                break;
            case ',':
                add_token(TokenType::COMMA);
                break;
            case '.':
                add_token(TokenType::DOT);
                break;
            case '+':
                add_token(TokenType::PLUS);
                break;
            case '*':
                add_token(TokenType::STAR);
                break;
            case '-':
                if (match('>')) {
                    add_token(TokenType::ARROW);
                } else if (match('-')) {
                    skip_line_comment();
                } else {
                    add_token(TokenType::MINUS);
                }
                break;
            case '>':
                add_token(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER);
                break;
            case '<':
                add_token(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
                break;
            case '=':
                add_token(TokenType::EQUAL);
                break;
            case '!':
                add_token(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG);
                break;
            case '"': {
                Result<void> string_result = scan_string();
                if (string_result.is_error()) {
                    return Result<std::vector<Token>>::error(string_result.error());
                }
                break;
            }
            default:
                if (std::isdigit(static_cast<unsigned char>(c))) {
                    Result<void> number_result = scan_number();
                    if (number_result.is_error()) {
                        return Result<std::vector<Token>>::error(number_result.error());
                    }
                } else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                    scan_identifier();
                } else {
                    std::ostringstream message;
                    message << "invalid character '" << c << "' at line " << line_
                            << ", column " << token_column_;
                    return Result<std::vector<Token>>::error(message.str());
                }
                break;
        }
    }

    tokens_.push_back(Token(TokenType::END_OF_FILE, "", line_, column_));
    return Result<std::vector<Token>>::ok(tokens_);
}

bool Lexer::is_at_end() const {
    return current_ >= source_.size();
}

char Lexer::advance() {
    char c = source_[current_++];
    if (c == '\n') {
        ++line_;
        column_ = 1;
    } else {
        ++column_;
    }
    return c;
}

char Lexer::peek() const {
    if (is_at_end()) {
        return '\0';
    }
    return source_[current_];
}

char Lexer::peek_next() const {
    if (current_ + 1 >= source_.size()) {
        return '\0';
    }
    return source_[current_ + 1];
}

bool Lexer::match(char expected) {
    if (is_at_end() || source_[current_] != expected) {
        return false;
    }
    advance();
    return true;
}

void Lexer::add_token(TokenType type) {
    tokens_.push_back(Token(type, source_.substr(start_, current_ - start_), line_, token_column_));
}

void Lexer::add_token(TokenType type, const PropertyValue& literal) {
    tokens_.push_back(Token(type, source_.substr(start_, current_ - start_), line_, token_column_, literal));
}

void Lexer::skip_whitespace() {
    while (!is_at_end()) {
        char c = peek();
        if (c == ' ' || c == '\r' || c == '\t') {
            advance();
        } else if (c == '\n') {
            advance();
        } else {
            break;
        }
    }
}

void Lexer::skip_line_comment() {
    while (!is_at_end() && peek() != '\n') {
        advance();
    }
}

Result<void> Lexer::scan_string() {
    std::string value;
    while (!is_at_end() && peek() != '"') {
        char c = advance();
        if (c == '\\' && !is_at_end()) {
            char escaped = advance();
            if (escaped == 'n') {
                value.push_back('\n');
            } else if (escaped == '"' || escaped == '\\') {
                value.push_back(escaped);
            } else {
                value.push_back(escaped);
            }
        } else {
            value.push_back(c);
        }
    }
    if (is_at_end()) {
        return Result<void>::error("unterminated string at line " + std::to_string(line_));
    }
    advance();
    add_token(TokenType::STRING, PropertyValue::string_value(value));
    return Result<void>::ok();
}

Result<void> Lexer::scan_number() {
    while (std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    bool is_double = false;
    if (peek() == '.' && std::isdigit(static_cast<unsigned char>(peek_next()))) {
        is_double = true;
        advance();
        while (std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }
    }

    std::string text = source_.substr(start_, current_ - start_);
    if (is_double) {
        add_token(TokenType::DOUBLE, PropertyValue::double_value(std::strtod(text.c_str(), 0)));
    } else {
        add_token(TokenType::INTEGER, PropertyValue::int_value(std::strtoll(text.c_str(), 0, 10)));
    }
    return Result<void>::ok();
}

void Lexer::scan_identifier() {
    while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
        advance();
    }
    std::string text = source_.substr(start_, current_ - start_);
    std::string upper = uppercase(text);
    const std::unordered_map<std::string, TokenType>& map = keywords();
    std::unordered_map<std::string, TokenType>::const_iterator it = map.find(upper);
    if (it == map.end()) {
        add_token(TokenType::IDENTIFIER);
    } else if (it->second == TokenType::TRUE) {
        add_token(TokenType::TRUE, PropertyValue::bool_value(true));
    } else if (it->second == TokenType::FALSE) {
        add_token(TokenType::FALSE, PropertyValue::bool_value(false));
    } else {
        add_token(it->second);
    }
}

std::string token_type_name(TokenType type) {
    switch (type) {
        case TokenType::END_OF_FILE:
            return "end of file";
        case TokenType::IDENTIFIER:
            return "identifier";
        case TokenType::STRING:
            return "string";
        case TokenType::INTEGER:
            return "integer";
        case TokenType::DOUBLE:
            return "double";
        case TokenType::CREATE:
            return "CREATE";
        case TokenType::MATCH:
            return "MATCH";
        case TokenType::RETURN:
            return "RETURN";
        case TokenType::WHERE:
            return "WHERE";
        case TokenType::DELETE:
            return "DELETE";
        case TokenType::SET:
            return "SET";
        case TokenType::SHOW:
            return "SHOW";
        case TokenType::SAVE:
            return "SAVE";
        case TokenType::LOAD:
            return "LOAD";
        case TokenType::CLEAR:
            return "CLEAR";
        case TokenType::HELP:
            return "HELP";
        case TokenType::EXIT:
            return "EXIT";
        case TokenType::QUIT:
            return "QUIT";
        case TokenType::BFS:
            return "BFS";
        case TokenType::DFS:
            return "DFS";
        case TokenType::SHORTEST_PATH:
            return "SHORTEST_PATH";
        case TokenType::PAGERANK:
            return "PAGERANK";
        case TokenType::FROM:
            return "FROM";
        case TokenType::TO:
            return "TO";
        case TokenType::MAX_DEPTH:
            return "MAX_DEPTH";
        case TokenType::ITERATIONS:
            return "ITERATIONS";
        case TokenType::DAMPING:
            return "DAMPING";
        case TokenType::WEIGHT:
            return "WEIGHT";
        case TokenType::NODES:
            return "NODES";
        case TokenType::EDGES:
            return "EDGES";
        case TokenType::STATS:
            return "STATS";
        case TokenType::AND:
            return "AND";
        case TokenType::OR:
            return "OR";
        case TokenType::NOT:
            return "NOT";
        case TokenType::TRUE:
            return "TRUE";
        case TokenType::FALSE:
            return "FALSE";
        case TokenType::LEFT_PAREN:
            return "(";
        case TokenType::RIGHT_PAREN:
            return ")";
        case TokenType::LEFT_BRACKET:
            return "[";
        case TokenType::RIGHT_BRACKET:
            return "]";
        case TokenType::LEFT_BRACE:
            return "{";
        case TokenType::RIGHT_BRACE:
            return "}";
        case TokenType::COLON:
            return ":";
        case TokenType::COMMA:
            return ",";
        case TokenType::DOT:
            return ".";
        case TokenType::MINUS:
            return "-";
        case TokenType::ARROW:
            return "->";
        case TokenType::GREATER:
            return ">";
        case TokenType::LESS:
            return "<";
        case TokenType::EQUAL:
            return "=";
        case TokenType::BANG:
            return "!";
        case TokenType::PLUS:
            return "+";
        case TokenType::STAR:
            return "*";
        case TokenType::GREATER_EQUAL:
            return ">=";
        case TokenType::LESS_EQUAL:
            return "<=";
        case TokenType::BANG_EQUAL:
            return "!=";
    }
    return "unknown";
}

} // namespace graphforge

