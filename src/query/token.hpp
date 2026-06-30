#pragma once

#include <string>

#include "core/property.hpp"

namespace graphforge {

enum class TokenType {
    END_OF_FILE,
    IDENTIFIER,
    STRING,
    INTEGER,
    DOUBLE,

    CREATE,
    MATCH,
    RETURN,
    WHERE,
    DELETE,
    SET,
    SHOW,
    SAVE,
    LOAD,
    CLEAR,
    HELP,
    EXIT,
    QUIT,
    BFS,
    DFS,
    SHORTEST_PATH,
    PAGERANK,
    FROM,
    TO,
    MAX_DEPTH,
    ITERATIONS,
    DAMPING,
    WEIGHT,
    NODES,
    EDGES,
    STATS,
    AND,
    OR,
    NOT,
    TRUE,
    FALSE,

    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACKET,
    RIGHT_BRACKET,
    LEFT_BRACE,
    RIGHT_BRACE,
    COLON,
    COMMA,
    DOT,
    MINUS,
    ARROW,
    GREATER,
    LESS,
    EQUAL,
    BANG,
    PLUS,
    STAR,
    GREATER_EQUAL,
    LESS_EQUAL,
    BANG_EQUAL
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
    PropertyValue literal;
    bool has_literal;

    Token()
        : type(TokenType::END_OF_FILE),
          lexeme(),
          line(1),
          column(1),
          literal(),
          has_literal(false) {}

    Token(TokenType token_type, const std::string& token_lexeme, int token_line, int token_column)
        : type(token_type),
          lexeme(token_lexeme),
          line(token_line),
          column(token_column),
          literal(),
          has_literal(false) {}

    Token(TokenType token_type,
          const std::string& token_lexeme,
          int token_line,
          int token_column,
          const PropertyValue& token_literal)
        : type(token_type),
          lexeme(token_lexeme),
          line(token_line),
          column(token_column),
          literal(token_literal),
          has_literal(true) {}
};

std::string token_type_name(TokenType type);

} // namespace graphforge

