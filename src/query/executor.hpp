#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/graph.hpp"
#include "query/ast.hpp"
#include "utils/result.hpp"

namespace graphforge {

struct QueryResult {
    std::string text;
    bool should_exit;

    QueryResult() : text(), should_exit(false) {}
};

class Executor {
public:
    Executor();

    Result<QueryResult> execute(const std::string& query);
    Result<QueryResult> execute(const Statement& stmt);

    const Graph& graph() const;
    Graph& graph();

private:
    struct Binding {
        std::unordered_map<std::string, std::uint64_t> nodes;
        std::unordered_map<std::string, std::uint64_t> edges;
    };

    Result<QueryResult> execute_create_node(const Statement& stmt);
    Result<QueryResult> execute_match_create_edge(const Statement& stmt);
    Result<QueryResult> execute_match_return(const Statement& stmt);
    Result<QueryResult> execute_match_delete(const Statement& stmt);
    Result<QueryResult> execute_match_set(const Statement& stmt);
    Result<QueryResult> execute_show(const Statement& stmt);
    Result<QueryResult> execute_save(const Statement& stmt);
    Result<QueryResult> execute_load(const Statement& stmt);
    Result<QueryResult> execute_bfs(const Statement& stmt);
    Result<QueryResult> execute_dfs(const Statement& stmt);
    Result<QueryResult> execute_shortest_path(const Statement& stmt);
    Result<QueryResult> execute_pagerank(const Statement& stmt);

    Result<std::vector<Binding>> match_clause(const MatchClause& match,
                                              const std::shared_ptr<Expr>& where);
    Result<void> build_node_bindings(const std::vector<NodePattern>& patterns,
                                     std::size_t index,
                                     Binding curr,
                                     std::vector<Binding>& bindings);
    Result<std::vector<Binding>> match_relationship(const MatchClause& match);
    std::vector<std::uint64_t> candidate_nodes(const NodePattern& pattern) const;
    bool node_matches(std::uint64_t node_id, const NodePattern& pattern) const;
    bool edge_matches(const Edge& edge, const EdgePattern& pattern) const;
    bool property_constraints_match(
        const std::unordered_map<std::string, PropertyValue>& properties,
        const std::vector<PropertyLiteral>& constraints) const;

    Result<PropertyValue> eval_expr(const std::shared_ptr<Expr>& expr, const Binding& binding) const;
    Result<bool> eval_where(const std::shared_ptr<Expr>& expr, const Binding& binding) const;
    Result<std::uint64_t> find_single_node(const NodePattern& pattern) const;
    Result<std::unordered_map<std::string, PropertyValue>> properties_to_map(
        const std::vector<PropertyLiteral>& properties) const;

    std::string render_return_value(const ReturnItem& item, const Binding& binding) const;
    Result<PropertyValue> get_bound_property(const std::string& variable,
                                             const std::string& property,
                                             const Binding& binding) const;
    static std::string property_map_text(const std::unordered_map<std::string, PropertyValue>& properties);
    std::string node_text(std::uint64_t node_id) const;
    std::string edge_text(std::uint64_t edge_id) const;
    std::string identifying_value(std::uint64_t node_id) const;
    static std::string help_text();

    Graph graph_;
};

} // namespace graphforge

