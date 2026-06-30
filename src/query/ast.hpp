#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/property.hpp"

namespace graphforge {

struct PropertyLiteral {
    std::string key;
    PropertyValue value;
};

struct NodePattern {
    std::string variable;
    std::string label;
    std::vector<PropertyLiteral> properties;
};

struct EdgePattern {
    std::string variable;
    std::string type;
    std::vector<PropertyLiteral> properties;
};

enum class ExprKind {
    LITERAL,
    PROPERTY,
    UNARY,
    BINARY
};

struct Expr {
    ExprKind kind;
    PropertyValue literal;
    std::string variable;
    std::string property;
    std::string op;
    std::shared_ptr<Expr> left;
    std::shared_ptr<Expr> right;

    Expr() : kind(ExprKind::LITERAL), literal(), variable(), property(), op(), left(), right() {}

    static std::shared_ptr<Expr> literal_expr(const PropertyValue& value) {
        std::shared_ptr<Expr> expr(new Expr());
        expr->kind = ExprKind::LITERAL;
        expr->literal = value;
        return expr;
    }

    static std::shared_ptr<Expr> property_expr(const std::string& variable_name,
                                               const std::string& property_name) {
        std::shared_ptr<Expr> expr(new Expr());
        expr->kind = ExprKind::PROPERTY;
        expr->variable = variable_name;
        expr->property = property_name;
        return expr;
    }

    static std::shared_ptr<Expr> unary_expr(const std::string& op_name, const std::shared_ptr<Expr>& rhs) {
        std::shared_ptr<Expr> expr(new Expr());
        expr->kind = ExprKind::UNARY;
        expr->op = op_name;
        expr->right = rhs;
        return expr;
    }

    static std::shared_ptr<Expr> binary_expr(const std::shared_ptr<Expr>& lhs,
                                             const std::string& op_name,
                                             const std::shared_ptr<Expr>& rhs) {
        std::shared_ptr<Expr> expr(new Expr());
        expr->kind = ExprKind::BINARY;
        expr->left = lhs;
        expr->op = op_name;
        expr->right = rhs;
        return expr;
    }
};

struct MatchClause {
    std::vector<NodePattern> nodes;
    bool has_relationship;
    NodePattern left;
    EdgePattern edge;
    NodePattern right;

    MatchClause() : nodes(), has_relationship(false), left(), edge(), right() {}
};

struct ReturnItem {
    std::string variable;
    std::string property;
    bool has_property;

    ReturnItem() : variable(), property(), has_property(false) {}
};

enum class StatementType {
    CREATE_NODE,
    MATCH_CREATE_EDGE,
    MATCH_RETURN,
    MATCH_DELETE,
    MATCH_SET,
    BFS,
    DFS,
    SHORTEST_PATH,
    PAGERANK,
    SHOW,
    SAVE,
    LOAD,
    CLEAR,
    HELP,
    EXIT
};

enum class ShowKind {
    NODES,
    EDGES,
    STATS
};

struct Statement {
    StatementType type;
    NodePattern create_node;
    MatchClause match;
    std::shared_ptr<Expr> where;
    std::string create_edge_from_var;
    std::string create_edge_to_var;
    EdgePattern create_edge;
    std::vector<ReturnItem> return_items;
    std::string target_variable;
    std::string set_property;
    std::shared_ptr<Expr> set_value;
    NodePattern start_pattern;
    NodePattern end_pattern;
    int max_depth;
    int iterations;
    double damping;
    std::string weight_property;
    ShowKind show_kind;
    std::string filename;

    Statement()
        : type(StatementType::HELP),
          create_node(),
          match(),
          where(),
          create_edge_from_var(),
          create_edge_to_var(),
          create_edge(),
          return_items(),
          target_variable(),
          set_property(),
          set_value(),
          start_pattern(),
          end_pattern(),
          max_depth(-1),
          iterations(20),
          damping(0.85),
          weight_property("weight"),
          show_kind(ShowKind::STATS),
          filename() {}
};

} // namespace graphforge

