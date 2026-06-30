#pragma once

#include <string>
#include <vector>

#include "query/ast.hpp"
#include "query/token.hpp"
#include "utils/result.hpp"

namespace graphforge {

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);

    Result<Statement> parse();

private:
    Result<Statement> parse_create();
    Result<Statement> parse_match();
    Result<Statement> parse_algorithm(TokenType type);
    Result<Statement> parse_show();
    Result<Statement> parse_file_statement(TokenType type);

    Result<NodePattern> parse_node_pattern();
    Result<EdgePattern> parse_edge_pattern();
    Result<std::vector<PropertyLiteral>> parse_properties();
    Result<PropertyValue> parse_literal();
    Result<std::vector<ReturnItem>> parse_return_items();

    Result<std::shared_ptr<Expr>> parse_expression();
    Result<std::shared_ptr<Expr>> parse_or();
    Result<std::shared_ptr<Expr>> parse_and();
    Result<std::shared_ptr<Expr>> parse_not();
    Result<std::shared_ptr<Expr>> parse_comparison();
    Result<std::shared_ptr<Expr>> parse_primary();

    bool match(TokenType type);
    bool check(TokenType type) const;
    bool is_at_end() const;
    const Token& advance();
    const Token& peek() const;
    const Token& previous() const;
    Result<Token> consume(TokenType type, const std::string& message);
    Result<std::string> consume_identifier(const std::string& message);
    std::string error_at_current(const std::string& message) const;
    static bool is_comparison(TokenType type);
    static std::string op_text(TokenType type);

    std::vector<Token> tokens_;
    std::size_t current_;
};

} // namespace graphforge

