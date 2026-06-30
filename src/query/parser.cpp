#include "query/parser.hpp"

#include <cstdlib>
#include <sstream>

namespace graphforge {

Parser::Parser(const std::vector<Token>& tokens) : tokens_(tokens), current_(0) {}

Result<Statement> Parser::parse() {
    if (check(TokenType::END_OF_FILE)) {
        return Result<Statement>::error("empty query");
    }

    TokenType type = peek().type;
    if (type == TokenType::CREATE) {
        return parse_create();
    }
    if (type == TokenType::MATCH) {
        return parse_match();
    }
    if (type == TokenType::BFS || type == TokenType::DFS ||
        type == TokenType::SHORTEST_PATH || type == TokenType::PAGERANK) {
        return parse_algorithm(type);
    }
    if (type == TokenType::SHOW) {
        return parse_show();
    }
    if (type == TokenType::SAVE || type == TokenType::LOAD) {
        return parse_file_statement(type);
    }
    if (match(TokenType::CLEAR)) {
        Statement stmt;
        stmt.type = StatementType::CLEAR;
        return Result<Statement>::ok(stmt);
    }
    if (match(TokenType::HELP)) {
        Statement stmt;
        stmt.type = StatementType::HELP;
        return Result<Statement>::ok(stmt);
    }
    if (match(TokenType::EXIT) || match(TokenType::QUIT)) {
        Statement stmt;
        stmt.type = StatementType::EXIT;
        return Result<Statement>::ok(stmt);
    }
    return Result<Statement>::error(error_at_current("expected statement"));
}

Result<Statement> Parser::parse_create() {
    consume(TokenType::CREATE, "expected CREATE");
    Result<NodePattern> node = parse_node_pattern();
    if (node.is_error()) {
        return Result<Statement>::error(node.error());
    }
    Statement stmt;
    stmt.type = StatementType::CREATE_NODE;
    stmt.create_node = node.value();
    return Result<Statement>::ok(stmt);
}

Result<Statement> Parser::parse_match() {
    consume(TokenType::MATCH, "expected MATCH");
    Statement stmt;
    Result<NodePattern> first = parse_node_pattern();
    if (first.is_error()) {
        return Result<Statement>::error(first.error());
    }

    if (match(TokenType::MINUS)) {
        Result<Token> left_bracket = consume(TokenType::LEFT_BRACKET, "expected '[' in relationship pattern");
        if (left_bracket.is_error()) {
            return Result<Statement>::error(left_bracket.error());
        }
        Result<EdgePattern> edge = parse_edge_pattern();
        if (edge.is_error()) {
            return Result<Statement>::error(edge.error());
        }
        Result<Token> right_bracket = consume(TokenType::RIGHT_BRACKET, "expected ']' after relationship pattern");
        if (right_bracket.is_error()) {
            return Result<Statement>::error(right_bracket.error());
        }
        Result<Token> arrow = consume(TokenType::ARROW, "expected '->' in relationship pattern");
        if (arrow.is_error()) {
            return Result<Statement>::error(arrow.error());
        }
        Result<NodePattern> right = parse_node_pattern();
        if (right.is_error()) {
            return Result<Statement>::error(right.error());
        }
        stmt.match.has_relationship = true;
        stmt.match.left = first.value();
        stmt.match.edge = edge.value();
        stmt.match.right = right.value();
    } else {
        stmt.match.nodes.push_back(first.value());
        while (match(TokenType::COMMA)) {
            Result<NodePattern> next = parse_node_pattern();
            if (next.is_error()) {
                return Result<Statement>::error(next.error());
            }
            stmt.match.nodes.push_back(next.value());
        }
    }

    if (match(TokenType::WHERE)) {
        Result<std::shared_ptr<Expr>> where = parse_expression();
        if (where.is_error()) {
            return Result<Statement>::error(where.error());
        }
        stmt.where = where.value();
    }

    if (match(TokenType::CREATE)) {
        Result<NodePattern> from = parse_node_pattern();
        if (from.is_error()) {
            return Result<Statement>::error(from.error());
        }
        Result<Token> dash = consume(TokenType::MINUS, "expected '-' before edge create pattern");
        if (dash.is_error()) {
            return Result<Statement>::error(dash.error());
        }
        Result<Token> lb = consume(TokenType::LEFT_BRACKET, "expected '[' before edge create pattern");
        if (lb.is_error()) {
            return Result<Statement>::error(lb.error());
        }
        Result<EdgePattern> edge = parse_edge_pattern();
        if (edge.is_error()) {
            return Result<Statement>::error(edge.error());
        }
        Result<Token> rb = consume(TokenType::RIGHT_BRACKET, "expected ']' after edge create pattern");
        if (rb.is_error()) {
            return Result<Statement>::error(rb.error());
        }
        Result<Token> arrow = consume(TokenType::ARROW, "expected '->' after edge create pattern");
        if (arrow.is_error()) {
            return Result<Statement>::error(arrow.error());
        }
        Result<NodePattern> to = parse_node_pattern();
        if (to.is_error()) {
            return Result<Statement>::error(to.error());
        }
        stmt.type = StatementType::MATCH_CREATE_EDGE;
        stmt.create_edge_from_var = from.value().variable;
        stmt.create_edge_to_var = to.value().variable;
        stmt.create_edge = edge.value();
        return Result<Statement>::ok(stmt);
    }

    if (match(TokenType::RETURN)) {
        Result<std::vector<ReturnItem>> items = parse_return_items();
        if (items.is_error()) {
            return Result<Statement>::error(items.error());
        }
        stmt.type = StatementType::MATCH_RETURN;
        stmt.return_items = items.value();
        return Result<Statement>::ok(stmt);
    }

    if (match(TokenType::DELETE)) {
        Result<std::string> variable = consume_identifier("expected variable after DELETE");
        if (variable.is_error()) {
            return Result<Statement>::error(variable.error());
        }
        stmt.type = StatementType::MATCH_DELETE;
        stmt.target_variable = variable.value();
        return Result<Statement>::ok(stmt);
    }

    if (match(TokenType::SET)) {
        Result<std::string> variable = consume_identifier("expected variable before property in SET");
        if (variable.is_error()) {
            return Result<Statement>::error(variable.error());
        }
        Result<Token> dot = consume(TokenType::DOT, "expected '.' in SET target");
        if (dot.is_error()) {
            return Result<Statement>::error(dot.error());
        }
        Result<std::string> property = consume_identifier("expected property name in SET");
        if (property.is_error()) {
            return Result<Statement>::error(property.error());
        }
        Result<Token> equal = consume(TokenType::EQUAL, "expected '=' in SET");
        if (equal.is_error()) {
            return Result<Statement>::error(equal.error());
        }
        Result<std::shared_ptr<Expr>> value = parse_expression();
        if (value.is_error()) {
            return Result<Statement>::error(value.error());
        }
        stmt.type = StatementType::MATCH_SET;
        stmt.target_variable = variable.value();
        stmt.set_property = property.value();
        stmt.set_value = value.value();
        return Result<Statement>::ok(stmt);
    }

    return Result<Statement>::error(error_at_current("expected RETURN, CREATE, SET, or DELETE after MATCH"));
}

Result<Statement> Parser::parse_algorithm(TokenType type) {
    advance();
    Statement stmt;
    if (type == TokenType::BFS || type == TokenType::DFS) {
        stmt.type = type == TokenType::BFS ? StatementType::BFS : StatementType::DFS;
        Result<Token> from = consume(TokenType::FROM, "expected FROM");
        if (from.is_error()) {
            return Result<Statement>::error(from.error());
        }
        Result<NodePattern> start = parse_node_pattern();
        if (start.is_error()) {
            return Result<Statement>::error(start.error());
        }
        stmt.start_pattern = start.value();
        if (match(TokenType::MAX_DEPTH)) {
            Result<PropertyValue> depth = parse_literal();
            if (depth.is_error() || depth.value().type() != PropertyType::INTEGER) {
                return Result<Statement>::error(error_at_current("expected integer after MAX_DEPTH"));
            }
            stmt.max_depth = static_cast<int>(depth.value().as_int());
        }
        return Result<Statement>::ok(stmt);
    }

    if (type == TokenType::SHORTEST_PATH) {
        stmt.type = StatementType::SHORTEST_PATH;
        Result<Token> from = consume(TokenType::FROM, "expected FROM");
        if (from.is_error()) {
            return Result<Statement>::error(from.error());
        }
        Result<NodePattern> start = parse_node_pattern();
        if (start.is_error()) {
            return Result<Statement>::error(start.error());
        }
        Result<Token> to = consume(TokenType::TO, "expected TO");
        if (to.is_error()) {
            return Result<Statement>::error(to.error());
        }
        Result<NodePattern> end = parse_node_pattern();
        if (end.is_error()) {
            return Result<Statement>::error(end.error());
        }
        stmt.start_pattern = start.value();
        stmt.end_pattern = end.value();
        if (match(TokenType::WEIGHT)) {
            Result<std::string> weight = consume_identifier("expected weight property name");
            if (weight.is_error()) {
                return Result<Statement>::error(weight.error());
            }
            stmt.weight_property = weight.value();
        }
        return Result<Statement>::ok(stmt);
    }

    stmt.type = StatementType::PAGERANK;
    if (match(TokenType::ITERATIONS)) {
        Result<PropertyValue> iterations = parse_literal();
        if (iterations.is_error() || iterations.value().type() != PropertyType::INTEGER) {
            return Result<Statement>::error(error_at_current("expected integer after ITERATIONS"));
        }
        stmt.iterations = static_cast<int>(iterations.value().as_int());
    }
    if (match(TokenType::DAMPING)) {
        Result<PropertyValue> damping = parse_literal();
        if (damping.is_error() || !damping.value().is_numeric()) {
            return Result<Statement>::error(error_at_current("expected number after DAMPING"));
        }
        stmt.damping = damping.value().numeric_value();
    }
    return Result<Statement>::ok(stmt);
}

Result<Statement> Parser::parse_show() {
    consume(TokenType::SHOW, "expected SHOW");
    Statement stmt;
    stmt.type = StatementType::SHOW;
    if (match(TokenType::NODES)) {
        stmt.show_kind = ShowKind::NODES;
    } else if (match(TokenType::EDGES)) {
        stmt.show_kind = ShowKind::EDGES;
    } else if (match(TokenType::STATS)) {
        stmt.show_kind = ShowKind::STATS;
    } else {
        return Result<Statement>::error(error_at_current("expected NODES, EDGES, or STATS after SHOW"));
    }
    return Result<Statement>::ok(stmt);
}

Result<Statement> Parser::parse_file_statement(TokenType type) {
    advance();
    Result<PropertyValue> filename = parse_literal();
    if (filename.is_error() || filename.value().type() != PropertyType::STRING) {
        return Result<Statement>::error(error_at_current("expected filename string"));
    }
    Statement stmt;
    stmt.type = type == TokenType::SAVE ? StatementType::SAVE : StatementType::LOAD;
    stmt.filename = filename.value().as_string();
    return Result<Statement>::ok(stmt);
}

Result<NodePattern> Parser::parse_node_pattern() {
    Result<Token> left = consume(TokenType::LEFT_PAREN, "expected '('");
    if (left.is_error()) {
        return Result<NodePattern>::error(left.error());
    }
    NodePattern pattern;
    if (check(TokenType::IDENTIFIER)) {
        pattern.variable = advance().lexeme;
    }
    if (match(TokenType::COLON)) {
        Result<std::string> label = consume_identifier("expected label name");
        if (label.is_error()) {
            return Result<NodePattern>::error(label.error());
        }
        pattern.label = label.value();
    }
    if (check(TokenType::LEFT_BRACE)) {
        Result<std::vector<PropertyLiteral>> properties = parse_properties();
        if (properties.is_error()) {
            return Result<NodePattern>::error(properties.error());
        }
        pattern.properties = properties.value();
    }
    Result<Token> right = consume(TokenType::RIGHT_PAREN, "expected ')'");
    if (right.is_error()) {
        return Result<NodePattern>::error(right.error());
    }
    return Result<NodePattern>::ok(pattern);
}

Result<EdgePattern> Parser::parse_edge_pattern() {
    EdgePattern pattern;
    if (check(TokenType::IDENTIFIER)) {
        std::string first = advance().lexeme;
        if (match(TokenType::COLON)) {
            pattern.variable = first;
            Result<std::string> type = consume_identifier("expected relationship type");
            if (type.is_error()) {
                return Result<EdgePattern>::error(type.error());
            }
            pattern.type = type.value();
        } else {
            pattern.variable = first;
        }
    } else if (match(TokenType::COLON)) {
        Result<std::string> type = consume_identifier("expected relationship type");
        if (type.is_error()) {
            return Result<EdgePattern>::error(type.error());
        }
        pattern.type = type.value();
    }
    if (check(TokenType::LEFT_BRACE)) {
        Result<std::vector<PropertyLiteral>> properties = parse_properties();
        if (properties.is_error()) {
            return Result<EdgePattern>::error(properties.error());
        }
        pattern.properties = properties.value();
    }
    return Result<EdgePattern>::ok(pattern);
}

Result<std::vector<PropertyLiteral>> Parser::parse_properties() {
    Result<Token> left = consume(TokenType::LEFT_BRACE, "expected '{'");
    if (left.is_error()) {
        return Result<std::vector<PropertyLiteral>>::error(left.error());
    }
    std::vector<PropertyLiteral> properties;
    if (!check(TokenType::RIGHT_BRACE)) {
        do {
            Result<std::string> key = consume_identifier("expected property key");
            if (key.is_error()) {
                return Result<std::vector<PropertyLiteral>>::error(key.error());
            }
            Result<Token> colon = consume(TokenType::COLON, "expected ':' after property key");
            if (colon.is_error()) {
                return Result<std::vector<PropertyLiteral>>::error(colon.error());
            }
            Result<PropertyValue> value = parse_literal();
            if (value.is_error()) {
                return Result<std::vector<PropertyLiteral>>::error(value.error());
            }
            PropertyLiteral prop;
            prop.key = key.value();
            prop.value = value.value();
            properties.push_back(prop);
        } while (match(TokenType::COMMA));
    }
    Result<Token> right = consume(TokenType::RIGHT_BRACE, "expected '}' after properties");
    if (right.is_error()) {
        return Result<std::vector<PropertyLiteral>>::error(right.error());
    }
    return Result<std::vector<PropertyLiteral>>::ok(properties);
}

Result<PropertyValue> Parser::parse_literal() {
    if (match(TokenType::STRING) || match(TokenType::INTEGER) ||
        match(TokenType::DOUBLE) || match(TokenType::TRUE) || match(TokenType::FALSE)) {
        return Result<PropertyValue>::ok(previous().literal);
    }
    return Result<PropertyValue>::error(error_at_current("expected literal"));
}

Result<std::vector<ReturnItem>> Parser::parse_return_items() {
    std::vector<ReturnItem> items;
    do {
        Result<std::string> variable = consume_identifier("expected return variable");
        if (variable.is_error()) {
            return Result<std::vector<ReturnItem>>::error(variable.error());
        }
        ReturnItem item;
        item.variable = variable.value();
        if (match(TokenType::DOT)) {
            Result<std::string> property = consume_identifier("expected property after '.'");
            if (property.is_error()) {
                return Result<std::vector<ReturnItem>>::error(property.error());
            }
            item.has_property = true;
            item.property = property.value();
        }
        items.push_back(item);
    } while (match(TokenType::COMMA));
    return Result<std::vector<ReturnItem>>::ok(items);
}

Result<std::shared_ptr<Expr>> Parser::parse_expression() {
    return parse_or();
}

Result<std::shared_ptr<Expr>> Parser::parse_or() {
    Result<std::shared_ptr<Expr>> expr = parse_and();
    if (expr.is_error()) {
        return expr;
    }
    while (match(TokenType::OR)) {
        Result<std::shared_ptr<Expr>> rhs = parse_and();
        if (rhs.is_error()) {
            return rhs;
        }
        expr = Result<std::shared_ptr<Expr>>::ok(Expr::binary_expr(expr.value(), "OR", rhs.value()));
    }
    return expr;
}

Result<std::shared_ptr<Expr>> Parser::parse_and() {
    Result<std::shared_ptr<Expr>> expr = parse_not();
    if (expr.is_error()) {
        return expr;
    }
    while (match(TokenType::AND)) {
        Result<std::shared_ptr<Expr>> rhs = parse_not();
        if (rhs.is_error()) {
            return rhs;
        }
        expr = Result<std::shared_ptr<Expr>>::ok(Expr::binary_expr(expr.value(), "AND", rhs.value()));
    }
    return expr;
}

Result<std::shared_ptr<Expr>> Parser::parse_not() {
    if (match(TokenType::NOT)) {
        Result<std::shared_ptr<Expr>> rhs = parse_not();
        if (rhs.is_error()) {
            return rhs;
        }
        return Result<std::shared_ptr<Expr>>::ok(Expr::unary_expr("NOT", rhs.value()));
    }
    return parse_comparison();
}

Result<std::shared_ptr<Expr>> Parser::parse_comparison() {
    Result<std::shared_ptr<Expr>> expr = parse_primary();
    if (expr.is_error()) {
        return expr;
    }
    if (is_comparison(peek().type)) {
        TokenType op = advance().type;
        Result<std::shared_ptr<Expr>> rhs = parse_primary();
        if (rhs.is_error()) {
            return rhs;
        }
        return Result<std::shared_ptr<Expr>>::ok(Expr::binary_expr(expr.value(), op_text(op), rhs.value()));
    }
    return expr;
}

Result<std::shared_ptr<Expr>> Parser::parse_primary() {
    if (match(TokenType::STRING) || match(TokenType::INTEGER) ||
        match(TokenType::DOUBLE) || match(TokenType::TRUE) || match(TokenType::FALSE)) {
        return Result<std::shared_ptr<Expr>>::ok(Expr::literal_expr(previous().literal));
    }
    if (match(TokenType::IDENTIFIER)) {
        std::string variable = previous().lexeme;
        Result<Token> dot = consume(TokenType::DOT, "expected '.' after variable in expression");
        if (dot.is_error()) {
            return Result<std::shared_ptr<Expr>>::error(dot.error());
        }
        Result<std::string> property = consume_identifier("expected property name in expression");
        if (property.is_error()) {
            return Result<std::shared_ptr<Expr>>::error(property.error());
        }
        return Result<std::shared_ptr<Expr>>::ok(Expr::property_expr(variable, property.value()));
    }
    if (match(TokenType::LEFT_PAREN)) {
        Result<std::shared_ptr<Expr>> expr = parse_expression();
        if (expr.is_error()) {
            return expr;
        }
        Result<Token> right = consume(TokenType::RIGHT_PAREN, "expected ')' after expression");
        if (right.is_error()) {
            return Result<std::shared_ptr<Expr>>::error(right.error());
        }
        return expr;
    }
    return Result<std::shared_ptr<Expr>>::error(error_at_current("expected expression"));
}

bool Parser::match(TokenType type) {
    if (!check(type)) {
        return false;
    }
    advance();
    return true;
}

bool Parser::check(TokenType type) const {
    if (is_at_end()) {
        return type == TokenType::END_OF_FILE;
    }
    return peek().type == type;
}

bool Parser::is_at_end() const {
    return peek().type == TokenType::END_OF_FILE;
}

const Token& Parser::advance() {
    if (!is_at_end()) {
        ++current_;
    }
    return previous();
}

const Token& Parser::peek() const {
    return tokens_[current_];
}

const Token& Parser::previous() const {
    return tokens_[current_ - 1];
}

Result<Token> Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) {
        return Result<Token>::ok(advance());
    }
    return Result<Token>::error(error_at_current(message));
}

Result<std::string> Parser::consume_identifier(const std::string& message) {
    if (check(TokenType::IDENTIFIER)) {
        return Result<std::string>::ok(advance().lexeme);
    }
    return Result<std::string>::error(error_at_current(message));
}

std::string Parser::error_at_current(const std::string& message) const {
    std::ostringstream out;
    out << message << " at line " << peek().line << ", column " << peek().column
        << " near '" << peek().lexeme << "'";
    return out.str();
}

bool Parser::is_comparison(TokenType type) {
    return type == TokenType::EQUAL || type == TokenType::BANG_EQUAL ||
           type == TokenType::GREATER || type == TokenType::LESS ||
           type == TokenType::GREATER_EQUAL || type == TokenType::LESS_EQUAL;
}

std::string Parser::op_text(TokenType type) {
    switch (type) {
        case TokenType::EQUAL:
            return "=";
        case TokenType::BANG_EQUAL:
            return "!=";
        case TokenType::GREATER:
            return ">";
        case TokenType::LESS:
            return "<";
        case TokenType::GREATER_EQUAL:
            return ">=";
        case TokenType::LESS_EQUAL:
            return "<=";
        default:
            return "";
    }
}

} // namespace graphforge

