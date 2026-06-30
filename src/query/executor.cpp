#include "query/executor.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <set>
#include <sstream>

#include "algo/pathfinding.hpp"
#include "algo/ranking.hpp"
#include "algo/traversal.hpp"
#include "query/lexer.hpp"
#include "query/parser.hpp"
#include "storage/storage_engine.hpp"
#include "utils/table_printer.hpp"

namespace graphforge {

namespace {

std::string number_text(double value) {
    std::ostringstream out;
    out << std::setprecision(12) << value;
    std::string text = out.str();
    std::size_t dot = text.find('.');
    if (dot != std::string::npos) {
        while (!text.empty() && text[text.size() - 1] == '0') {
            text.erase(text.size() - 1);
        }
        if (!text.empty() && text[text.size() - 1] == '.') {
            text.erase(text.size() - 1);
        }
    }
    return text;
}

std::string join_strings(const std::vector<std::string>& values, const std::string& sep) {
    std::ostringstream out;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            out << sep;
        }
        out << values[i];
    }
    return out.str();
}

} // namespace

Executor::Executor() : graph_() {}

Result<QueryResult> Executor::execute(const std::string& query) {
    Lexer lexer(query);
    Result<std::vector<Token>> tokens = lexer.scan_tokens();
    if (tokens.is_error()) {
        return Result<QueryResult>::error(tokens.error());
    }
    Parser parser(tokens.value());
    Result<Statement> stmt = parser.parse();
    if (stmt.is_error()) {
        return Result<QueryResult>::error(stmt.error());
    }
    return execute(stmt.value());
}

Result<QueryResult> Executor::execute(const Statement& stmt) {
    switch (stmt.type) {
        case StatementType::CREATE_NODE:
            return execute_create_node(stmt);
        case StatementType::MATCH_CREATE_EDGE:
            return execute_match_create_edge(stmt);
        case StatementType::MATCH_RETURN:
            return execute_match_return(stmt);
        case StatementType::MATCH_DELETE:
            return execute_match_delete(stmt);
        case StatementType::MATCH_SET:
            return execute_match_set(stmt);
        case StatementType::BFS:
            return execute_bfs(stmt);
        case StatementType::DFS:
            return execute_dfs(stmt);
        case StatementType::SHORTEST_PATH:
            return execute_shortest_path(stmt);
        case StatementType::PAGERANK:
            return execute_pagerank(stmt);
        case StatementType::SHOW:
            return execute_show(stmt);
        case StatementType::SAVE:
            return execute_save(stmt);
        case StatementType::LOAD:
            return execute_load(stmt);
        case StatementType::CLEAR: {
            graph_.clear();
            QueryResult result;
            result.text = "graph cleared";
            return Result<QueryResult>::ok(result);
        }
        case StatementType::HELP: {
            QueryResult result;
            result.text = help_text();
            return Result<QueryResult>::ok(result);
        }
        case StatementType::EXIT: {
            QueryResult result;
            result.should_exit = true;
            result.text = "bye";
            return Result<QueryResult>::ok(result);
        }
    }
    return Result<QueryResult>::error("unsupported statement");
}

const Graph& Executor::graph() const {
    return graph_;
}

Graph& Executor::graph() {
    return graph_;
}

Result<QueryResult> Executor::execute_create_node(const Statement& stmt) {
    Result<std::unordered_map<std::string, PropertyValue>> properties =
        properties_to_map(stmt.create_node.properties);
    if (properties.is_error()) {
        return Result<QueryResult>::error(properties.error());
    }
    Result<std::uint64_t> id = graph_.add_node(stmt.create_node.label, properties.value());
    if (id.is_error()) {
        return Result<QueryResult>::error(id.error());
    }
    QueryResult result;
    result.text = "created node " + std::to_string(id.value());
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_match_create_edge(const Statement& stmt) {
    Result<std::vector<Binding>> bindings = match_clause(stmt.match, stmt.where);
    if (bindings.is_error()) {
        return Result<QueryResult>::error(bindings.error());
    }
    Result<std::unordered_map<std::string, PropertyValue>> properties =
        properties_to_map(stmt.create_edge.properties);
    if (properties.is_error()) {
        return Result<QueryResult>::error(properties.error());
    }

    int created = 0;
    for (std::size_t i = 0; i < bindings.value().size(); ++i) {
        Binding& binding = bindings.value()[i];
        if (binding.nodes.find(stmt.create_edge_from_var) == binding.nodes.end() ||
            binding.nodes.find(stmt.create_edge_to_var) == binding.nodes.end()) {
            return Result<QueryResult>::error("CREATE edge requires variables bound by MATCH");
        }
        Result<std::uint64_t> edge_id = graph_.add_edge(binding.nodes[stmt.create_edge_from_var],
                                                        binding.nodes[stmt.create_edge_to_var],
                                                        stmt.create_edge.type,
                                                        properties.value());
        if (edge_id.is_error()) {
            return Result<QueryResult>::error(edge_id.error());
        }
        ++created;
    }

    QueryResult result;
    result.text = "created " + std::to_string(created) + (created == 1 ? " edge" : " edges");
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_match_return(const Statement& stmt) {
    Result<std::vector<Binding>> bindings = match_clause(stmt.match, stmt.where);
    if (bindings.is_error()) {
        return Result<QueryResult>::error(bindings.error());
    }

    std::vector<std::string> headers;
    for (std::size_t i = 0; i < stmt.return_items.size(); ++i) {
        const ReturnItem& item = stmt.return_items[i];
        headers.push_back(item.has_property ? item.variable + "." + item.property : item.variable);
    }

    std::vector<std::vector<std::string>> rows;
    for (std::size_t r = 0; r < bindings.value().size(); ++r) {
        std::vector<std::string> row;
        for (std::size_t c = 0; c < stmt.return_items.size(); ++c) {
            row.push_back(render_return_value(stmt.return_items[c], bindings.value()[r]));
        }
        rows.push_back(row);
    }

    QueryResult result;
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_match_delete(const Statement& stmt) {
    Result<std::vector<Binding>> bindings = match_clause(stmt.match, stmt.where);
    if (bindings.is_error()) {
        return Result<QueryResult>::error(bindings.error());
    }

    std::set<std::uint64_t> node_ids;
    std::set<std::uint64_t> edge_ids;
    for (std::size_t i = 0; i < bindings.value().size(); ++i) {
        const Binding& binding = bindings.value()[i];
        std::unordered_map<std::string, std::uint64_t>::const_iterator node_it =
            binding.nodes.find(stmt.target_variable);
        if (node_it != binding.nodes.end()) {
            node_ids.insert(node_it->second);
        }
        std::unordered_map<std::string, std::uint64_t>::const_iterator edge_it =
            binding.edges.find(stmt.target_variable);
        if (edge_it != binding.edges.end()) {
            edge_ids.insert(edge_it->second);
        }
    }
    if (node_ids.empty() && edge_ids.empty()) {
        return Result<QueryResult>::error("DELETE variable is not bound");
    }

    int deleted_edges = 0;
    for (std::set<std::uint64_t>::const_iterator it = edge_ids.begin(); it != edge_ids.end(); ++it) {
        if (graph_.get_edge(*it).is_ok()) {
            Result<void> removed = graph_.remove_edge(*it);
            if (removed.is_error()) {
                return Result<QueryResult>::error(removed.error());
            }
            ++deleted_edges;
        }
    }

    int deleted_nodes = 0;
    for (std::set<std::uint64_t>::const_iterator it = node_ids.begin(); it != node_ids.end(); ++it) {
        if (graph_.get_node(*it).is_ok()) {
            std::size_t before_edges = graph_.edge_count();
            Result<void> removed = graph_.remove_node(*it);
            if (removed.is_error()) {
                return Result<QueryResult>::error(removed.error());
            }
            deleted_edges += static_cast<int>(before_edges - graph_.edge_count());
            ++deleted_nodes;
        }
    }

    QueryResult result;
    result.text = "deleted " + std::to_string(deleted_nodes) + " nodes, " +
                  std::to_string(deleted_edges) + " edges";
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_match_set(const Statement& stmt) {
    Result<std::vector<Binding>> bindings = match_clause(stmt.match, stmt.where);
    if (bindings.is_error()) {
        return Result<QueryResult>::error(bindings.error());
    }

    int updated = 0;
    for (std::size_t i = 0; i < bindings.value().size(); ++i) {
        Binding& binding = bindings.value()[i];
        Result<PropertyValue> value = eval_expr(stmt.set_value, binding);
        if (value.is_error()) {
            return Result<QueryResult>::error(value.error());
        }
        if (binding.nodes.find(stmt.target_variable) != binding.nodes.end()) {
            Result<void> set = graph_.set_node_property(binding.nodes[stmt.target_variable],
                                                        stmt.set_property,
                                                        value.value());
            if (set.is_error()) {
                return Result<QueryResult>::error(set.error());
            }
            ++updated;
        } else if (binding.edges.find(stmt.target_variable) != binding.edges.end()) {
            Result<void> set = graph_.set_edge_property(binding.edges[stmt.target_variable],
                                                        stmt.set_property,
                                                        value.value());
            if (set.is_error()) {
                return Result<QueryResult>::error(set.error());
            }
            ++updated;
        } else {
            return Result<QueryResult>::error("SET variable is not bound");
        }
    }

    QueryResult result;
    result.text = "updated " + std::to_string(updated) + (updated == 1 ? " value" : " values");
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_show(const Statement& stmt) {
    QueryResult result;
    if (stmt.show_kind == ShowKind::NODES) {
        std::vector<std::string> headers;
        headers.push_back("id");
        headers.push_back("label");
        headers.push_back("properties");
        std::vector<std::vector<std::string>> rows;
        std::vector<std::uint64_t> ids = graph_.all_node_ids();
        for (std::size_t i = 0; i < ids.size(); ++i) {
            Result<const Node*> node = static_cast<const Graph&>(graph_).get_node(ids[i]);
            if (node.is_ok()) {
                std::vector<std::string> row;
                row.push_back(std::to_string(node.value()->id));
                row.push_back(node.value()->label);
                row.push_back(property_map_text(node.value()->properties));
                rows.push_back(row);
            }
        }
        result.text = TablePrinter::print(headers, rows);
        return Result<QueryResult>::ok(result);
    }
    if (stmt.show_kind == ShowKind::EDGES) {
        std::vector<std::string> headers;
        headers.push_back("id");
        headers.push_back("source");
        headers.push_back("target");
        headers.push_back("type");
        headers.push_back("properties");
        std::vector<std::vector<std::string>> rows;
        std::vector<std::uint64_t> ids = graph_.all_edge_ids();
        for (std::size_t i = 0; i < ids.size(); ++i) {
            Result<const Edge*> edge = static_cast<const Graph&>(graph_).get_edge(ids[i]);
            if (edge.is_ok()) {
                std::vector<std::string> row;
                row.push_back(std::to_string(edge.value()->id));
                row.push_back(std::to_string(edge.value()->source));
                row.push_back(std::to_string(edge.value()->target));
                row.push_back(edge.value()->type);
                row.push_back(property_map_text(edge.value()->properties));
                rows.push_back(row);
            }
        }
        result.text = TablePrinter::print(headers, rows);
        return Result<QueryResult>::ok(result);
    }

    std::vector<std::string> headers;
    headers.push_back("metric");
    headers.push_back("value");
    std::vector<std::vector<std::string>> rows;
    rows.push_back(std::vector<std::string>{"nodes", std::to_string(graph_.node_count())});
    rows.push_back(std::vector<std::string>{"edges", std::to_string(graph_.edge_count())});
    std::unordered_map<std::string, std::size_t> labels = graph_.label_counts();
    std::vector<std::string> label_names;
    for (std::unordered_map<std::string, std::size_t>::const_iterator it = labels.begin(); it != labels.end(); ++it) {
        label_names.push_back(it->first);
    }
    std::sort(label_names.begin(), label_names.end());
    for (std::size_t i = 0; i < label_names.size(); ++i) {
        rows.push_back(std::vector<std::string>{"label:" + label_names[i], std::to_string(labels[label_names[i]])});
    }
    std::unordered_map<std::string, std::size_t> types = graph_.edge_type_counts();
    std::vector<std::string> type_names;
    for (std::unordered_map<std::string, std::size_t>::const_iterator it = types.begin(); it != types.end(); ++it) {
        type_names.push_back(it->first);
    }
    std::sort(type_names.begin(), type_names.end());
    for (std::size_t i = 0; i < type_names.size(); ++i) {
        rows.push_back(std::vector<std::string>{"edge:" + type_names[i], std::to_string(types[type_names[i]])});
    }
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_save(const Statement& stmt) {
    Result<void> saved = StorageEngine::save_graph(graph_, stmt.filename);
    if (saved.is_error()) {
        return Result<QueryResult>::error(saved.error());
    }
    QueryResult result;
    result.text = "saved graph to " + stmt.filename;
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_load(const Statement& stmt) {
    Result<Graph> loaded = StorageEngine::load_graph(stmt.filename);
    if (loaded.is_error()) {
        return Result<QueryResult>::error(loaded.error());
    }
    graph_ = loaded.value();
    QueryResult result;
    result.text = "loaded graph from " + stmt.filename;
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_bfs(const Statement& stmt) {
    Result<std::uint64_t> start = find_single_node(stmt.start_pattern);
    if (start.is_error()) {
        return Result<QueryResult>::error(start.error());
    }
    std::vector<BfsEntry> entries = breadth_first_search(graph_, start.value(), stmt.max_depth);
    std::vector<std::string> headers;
    headers.push_back("id");
    headers.push_back("label");
    headers.push_back("value");
    headers.push_back("depth");
    std::vector<std::vector<std::string>> rows;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        Result<const Node*> node = static_cast<const Graph&>(graph_).get_node(entries[i].node_id);
        if (node.is_ok()) {
            rows.push_back(std::vector<std::string>{
                std::to_string(entries[i].node_id),
                node.value()->label,
                identifying_value(entries[i].node_id),
                std::to_string(entries[i].depth)});
        }
    }
    QueryResult result;
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_dfs(const Statement& stmt) {
    Result<std::uint64_t> start = find_single_node(stmt.start_pattern);
    if (start.is_error()) {
        return Result<QueryResult>::error(start.error());
    }
    std::vector<DfsEntry> entries = depth_first_search_recursive(graph_, start.value(), stmt.max_depth);
    std::vector<std::string> headers;
    headers.push_back("id");
    headers.push_back("label");
    headers.push_back("value");
    headers.push_back("discover");
    headers.push_back("finish");
    std::vector<std::vector<std::string>> rows;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        Result<const Node*> node = static_cast<const Graph&>(graph_).get_node(entries[i].node_id);
        if (node.is_ok()) {
            rows.push_back(std::vector<std::string>{
                std::to_string(entries[i].node_id),
                node.value()->label,
                identifying_value(entries[i].node_id),
                std::to_string(entries[i].discovery_time),
                std::to_string(entries[i].finish_time)});
        }
    }
    QueryResult result;
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_shortest_path(const Statement& stmt) {
    Result<std::uint64_t> start = find_single_node(stmt.start_pattern);
    if (start.is_error()) {
        return Result<QueryResult>::error(start.error());
    }
    Result<std::uint64_t> end = find_single_node(stmt.end_pattern);
    if (end.is_error()) {
        return Result<QueryResult>::error(end.error());
    }
    Result<ShortestPathResult> path = dijkstra_shortest_path(graph_, start.value(), end.value(), stmt.weight_property);
    if (path.is_error()) {
        return Result<QueryResult>::error(path.error());
    }

    std::vector<std::string> parts;
    for (std::size_t i = 0; i < path.value().path.size(); ++i) {
        parts.push_back(identifying_value(path.value().path[i]));
    }
    std::vector<std::string> headers;
    headers.push_back("path");
    headers.push_back("distance");
    std::vector<std::vector<std::string>> rows;
    rows.push_back(std::vector<std::string>{join_strings(parts, " -> "), number_text(path.value().distance)});
    QueryResult result;
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<QueryResult> Executor::execute_pagerank(const Statement& stmt) {
    std::vector<PageRankEntry> entries = pagerank(graph_, stmt.iterations, stmt.damping);
    std::vector<std::string> headers;
    headers.push_back("rank");
    headers.push_back("id");
    headers.push_back("value");
    headers.push_back("score");
    std::vector<std::vector<std::string>> rows;
    std::size_t limit = std::min<std::size_t>(entries.size(), 10);
    for (std::size_t i = 0; i < limit; ++i) {
        rows.push_back(std::vector<std::string>{
            std::to_string(i + 1),
            std::to_string(entries[i].node_id),
            identifying_value(entries[i].node_id),
            number_text(entries[i].score)});
    }
    QueryResult result;
    result.text = TablePrinter::print(headers, rows);
    return Result<QueryResult>::ok(result);
}

Result<std::vector<Executor::Binding>> Executor::match_clause(const MatchClause& match,
                                                              const std::shared_ptr<Expr>& where) {
    Result<std::vector<Binding>> raw =
        match.has_relationship ? match_relationship(match) : Result<std::vector<Binding>>::ok(std::vector<Binding>());
    if (!match.has_relationship) {
        Binding empty;
        std::vector<Binding> bindings;
        Result<void> built = build_node_bindings(match.nodes, 0, empty, bindings);
        if (built.is_error()) {
            return Result<std::vector<Binding>>::error(built.error());
        }
        raw = Result<std::vector<Binding>>::ok(bindings);
    }
    if (raw.is_error()) {
        return raw;
    }

    if (!where) {
        return raw;
    }

    std::vector<Binding> filtered;
    for (std::size_t i = 0; i < raw.value().size(); ++i) {
        Result<bool> keep = eval_where(where, raw.value()[i]);
        if (keep.is_error()) {
            return Result<std::vector<Binding>>::error(keep.error());
        }
        if (keep.value()) {
            filtered.push_back(raw.value()[i]);
        }
    }
    return Result<std::vector<Binding>>::ok(filtered);
}

Result<void> Executor::build_node_bindings(const std::vector<NodePattern>& patterns,
                                           std::size_t index,
                                           Binding curr,
                                           std::vector<Binding>& bindings) {
    if (index == patterns.size()) {
        bindings.push_back(curr);
        return Result<void>::ok();
    }

    const NodePattern& pattern = patterns[index];
    std::vector<std::uint64_t> candidates = candidate_nodes(pattern);
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (!node_matches(candidates[i], pattern)) {
            continue;
        }
        Binding next = curr;
        if (!pattern.variable.empty()) {
            std::unordered_map<std::string, std::uint64_t>::const_iterator existing =
                next.nodes.find(pattern.variable);
            if (existing != next.nodes.end() && existing->second != candidates[i]) {
                continue;
            }
            next.nodes[pattern.variable] = candidates[i];
        }
        Result<void> rec = build_node_bindings(patterns, index + 1, next, bindings);
        if (rec.is_error()) {
            return rec;
        }
    }
    return Result<void>::ok();
}

Result<std::vector<Executor::Binding>> Executor::match_relationship(const MatchClause& match) {
    std::vector<Binding> bindings;
    std::vector<std::uint64_t> sources = candidate_nodes(match.left);
    for (std::size_t s = 0; s < sources.size(); ++s) {
        if (!node_matches(sources[s], match.left)) {
            continue;
        }
        std::vector<std::uint64_t> edge_ids = graph_.get_out_edges(sources[s]);
        for (std::size_t e = 0; e < edge_ids.size(); ++e) {
            Result<const Edge*> edge = static_cast<const Graph&>(graph_).get_edge(edge_ids[e]);
            if (edge.is_error() || !edge_matches(*edge.value(), match.edge)) {
                continue;
            }
            if (!node_matches(edge.value()->target, match.right)) {
                continue;
            }
            Binding binding;
            if (!match.left.variable.empty()) {
                binding.nodes[match.left.variable] = sources[s];
            }
            if (!match.right.variable.empty()) {
                binding.nodes[match.right.variable] = edge.value()->target;
            }
            if (!match.edge.variable.empty()) {
                binding.edges[match.edge.variable] = edge.value()->id;
            }
            bindings.push_back(binding);
        }
    }
    return Result<std::vector<Binding>>::ok(bindings);
}

std::vector<std::uint64_t> Executor::candidate_nodes(const NodePattern& pattern) const {
    if (!pattern.label.empty()) {
        return graph_.get_nodes_by_label(pattern.label);
    }
    return graph_.all_node_ids();
}

bool Executor::node_matches(std::uint64_t node_id, const NodePattern& pattern) const {
    Result<const Node*> node = graph_.get_node(node_id);
    if (node.is_error()) {
        return false;
    }
    if (!pattern.label.empty() && node.value()->label != pattern.label) {
        return false;
    }
    return property_constraints_match(node.value()->properties, pattern.properties);
}

bool Executor::edge_matches(const Edge& edge, const EdgePattern& pattern) const {
    if (!pattern.type.empty() && edge.type != pattern.type) {
        return false;
    }
    return property_constraints_match(edge.properties, pattern.properties);
}

bool Executor::property_constraints_match(
    const std::unordered_map<std::string, PropertyValue>& properties,
    const std::vector<PropertyLiteral>& constraints) const {
    for (std::size_t i = 0; i < constraints.size(); ++i) {
        std::unordered_map<std::string, PropertyValue>::const_iterator it = properties.find(constraints[i].key);
        if (it == properties.end()) {
            return false;
        }
        Result<bool> eq = it->second.equals(constraints[i].value);
        if (eq.is_error() || !eq.value()) {
            return false;
        }
    }
    return true;
}

Result<PropertyValue> Executor::eval_expr(const std::shared_ptr<Expr>& expr, const Binding& binding) const {
    if (!expr) {
        return Result<PropertyValue>::error("missing expression");
    }
    if (expr->kind == ExprKind::LITERAL) {
        return Result<PropertyValue>::ok(expr->literal);
    }
    if (expr->kind == ExprKind::PROPERTY) {
        return get_bound_property(expr->variable, expr->property, binding);
    }
    if (expr->kind == ExprKind::UNARY) {
        Result<PropertyValue> rhs = eval_expr(expr->right, binding);
        if (rhs.is_error()) {
            return rhs;
        }
        if (expr->op == "NOT") {
            if (rhs.value().type() != PropertyType::BOOLEAN) {
                return Result<PropertyValue>::error("NOT requires a boolean value");
            }
            return Result<PropertyValue>::ok(PropertyValue::bool_value(!rhs.value().as_bool()));
        }
    }

    Result<PropertyValue> lhs = eval_expr(expr->left, binding);
    if (lhs.is_error()) {
        return lhs;
    }
    Result<PropertyValue> rhs = eval_expr(expr->right, binding);
    if (rhs.is_error()) {
        return rhs;
    }

    if (expr->op == "AND" || expr->op == "OR") {
        if (lhs.value().type() != PropertyType::BOOLEAN || rhs.value().type() != PropertyType::BOOLEAN) {
            return Result<PropertyValue>::error(expr->op + " requires boolean values");
        }
        bool value = expr->op == "AND" ? (lhs.value().as_bool() && rhs.value().as_bool())
                                       : (lhs.value().as_bool() || rhs.value().as_bool());
        return Result<PropertyValue>::ok(PropertyValue::bool_value(value));
    }

    if (expr->op == "=" || expr->op == "!=") {
        Result<bool> eq = lhs.value().equals(rhs.value());
        if (eq.is_error()) {
            return Result<PropertyValue>::error(eq.error());
        }
        return Result<PropertyValue>::ok(PropertyValue::bool_value(expr->op == "=" ? eq.value() : !eq.value()));
    }

    Result<int> cmp = lhs.value().compare(rhs.value());
    if (cmp.is_error()) {
        return Result<PropertyValue>::error(cmp.error());
    }
    bool value = false;
    if (expr->op == ">") {
        value = cmp.value() > 0;
    } else if (expr->op == "<") {
        value = cmp.value() < 0;
    } else if (expr->op == ">=") {
        value = cmp.value() >= 0;
    } else if (expr->op == "<=") {
        value = cmp.value() <= 0;
    } else {
        return Result<PropertyValue>::error("unknown operator " + expr->op);
    }
    return Result<PropertyValue>::ok(PropertyValue::bool_value(value));
}

Result<bool> Executor::eval_where(const std::shared_ptr<Expr>& expr, const Binding& binding) const {
    Result<PropertyValue> value = eval_expr(expr, binding);
    if (value.is_error()) {
        return Result<bool>::error(value.error());
    }
    if (value.value().type() != PropertyType::BOOLEAN) {
        return Result<bool>::error("WHERE expression must evaluate to boolean");
    }
    return Result<bool>::ok(value.value().as_bool());
}

Result<std::uint64_t> Executor::find_single_node(const NodePattern& pattern) const {
    std::vector<std::uint64_t> candidates = candidate_nodes(pattern);
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        if (node_matches(candidates[i], pattern)) {
            return Result<std::uint64_t>::ok(candidates[i]);
        }
    }
    return Result<std::uint64_t>::error("no matching start node found");
}

Result<std::unordered_map<std::string, PropertyValue>> Executor::properties_to_map(
    const std::vector<PropertyLiteral>& properties) const {
    std::unordered_map<std::string, PropertyValue> map;
    for (std::size_t i = 0; i < properties.size(); ++i) {
        map[properties[i].key] = properties[i].value;
    }
    return Result<std::unordered_map<std::string, PropertyValue>>::ok(map);
}

std::string Executor::render_return_value(const ReturnItem& item, const Binding& binding) const {
    if (item.has_property) {
        Result<PropertyValue> value = get_bound_property(item.variable, item.property, binding);
        return value.is_ok() ? value.value().to_string() : "";
    }
    std::unordered_map<std::string, std::uint64_t>::const_iterator node_it = binding.nodes.find(item.variable);
    if (node_it != binding.nodes.end()) {
        return node_text(node_it->second);
    }
    std::unordered_map<std::string, std::uint64_t>::const_iterator edge_it = binding.edges.find(item.variable);
    if (edge_it != binding.edges.end()) {
        return edge_text(edge_it->second);
    }
    return "";
}

Result<PropertyValue> Executor::get_bound_property(const std::string& variable,
                                                   const std::string& property,
                                                   const Binding& binding) const {
    std::unordered_map<std::string, std::uint64_t>::const_iterator node_it = binding.nodes.find(variable);
    if (node_it != binding.nodes.end()) {
        Result<const Node*> node = graph_.get_node(node_it->second);
        if (node.is_error()) {
            return Result<PropertyValue>::error(node.error());
        }
        std::unordered_map<std::string, PropertyValue>::const_iterator prop_it =
            node.value()->properties.find(property);
        if (prop_it == node.value()->properties.end()) {
            return Result<PropertyValue>::error("no such property: " + variable + "." + property);
        }
        return Result<PropertyValue>::ok(prop_it->second);
    }

    std::unordered_map<std::string, std::uint64_t>::const_iterator edge_it = binding.edges.find(variable);
    if (edge_it != binding.edges.end()) {
        Result<const Edge*> edge = graph_.get_edge(edge_it->second);
        if (edge.is_error()) {
            return Result<PropertyValue>::error(edge.error());
        }
        std::unordered_map<std::string, PropertyValue>::const_iterator prop_it =
            edge.value()->properties.find(property);
        if (prop_it == edge.value()->properties.end()) {
            return Result<PropertyValue>::error("no such property: " + variable + "." + property);
        }
        return Result<PropertyValue>::ok(prop_it->second);
    }
    return Result<PropertyValue>::error("unknown variable: " + variable);
}

std::string Executor::property_map_text(const std::unordered_map<std::string, PropertyValue>& properties) {
    if (properties.empty()) {
        return "{}";
    }
    std::vector<std::string> keys;
    for (std::unordered_map<std::string, PropertyValue>::const_iterator it = properties.begin();
         it != properties.end();
         ++it) {
        keys.push_back(it->first);
    }
    std::sort(keys.begin(), keys.end());
    std::vector<std::string> parts;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        std::unordered_map<std::string, PropertyValue>::const_iterator it = properties.find(keys[i]);
        parts.push_back(keys[i] + ": " + it->second.to_literal());
    }
    return "{" + join_strings(parts, ", ") + "}";
}

std::string Executor::node_text(std::uint64_t node_id) const {
    Result<const Node*> node = graph_.get_node(node_id);
    if (node.is_error()) {
        return "";
    }
    return "#" + std::to_string(node_id) + ":" + node.value()->label + " " +
           property_map_text(node.value()->properties);
}

std::string Executor::edge_text(std::uint64_t edge_id) const {
    Result<const Edge*> edge = graph_.get_edge(edge_id);
    if (edge.is_error()) {
        return "";
    }
    return "#" + std::to_string(edge_id) + ":" + edge.value()->type + "(" +
           std::to_string(edge.value()->source) + "->" + std::to_string(edge.value()->target) + ") " +
           property_map_text(edge.value()->properties);
}

std::string Executor::identifying_value(std::uint64_t node_id) const {
    Result<const Node*> node = graph_.get_node(node_id);
    if (node.is_error()) {
        return std::to_string(node_id);
    }
    std::unordered_map<std::string, PropertyValue>::const_iterator name = node.value()->properties.find("name");
    if (name != node.value()->properties.end()) {
        return name->second.to_string();
    }
    std::unordered_map<std::string, PropertyValue>::const_iterator title = node.value()->properties.find("title");
    if (title != node.value()->properties.end()) {
        return title->second.to_string();
    }
    if (!node.value()->properties.empty()) {
        std::vector<std::string> keys;
        for (std::unordered_map<std::string, PropertyValue>::const_iterator it = node.value()->properties.begin();
             it != node.value()->properties.end();
             ++it) {
            keys.push_back(it->first);
        }
        std::sort(keys.begin(), keys.end());
        return node.value()->properties.find(keys[0])->second.to_string();
    }
    return std::to_string(node_id);
}

std::string Executor::help_text() {
    return "GraphForge commands:\n"
           "  CREATE (n:Label {key: \"value\"})\n"
           "  MATCH (n:Label) WHERE n.age > 20 RETURN n.name\n"
           "  MATCH (a:Label)-[:TYPE]->(b:Label) RETURN a.name, b.name\n"
           "  MATCH (n:Label {name: \"Alice\"}) SET n.age = 26\n"
           "  MATCH (n:Label {name: \"Alice\"}) DELETE n\n"
           "  BFS FROM (n:Label {name: \"Alice\"}) MAX_DEPTH 3\n"
           "  DFS FROM (n:Label {name: \"Alice\"}) MAX_DEPTH 3\n"
           "  SHORTEST_PATH FROM (a:City {name: \"A\"}) TO (b:City {name: \"B\"}) WEIGHT distance\n"
           "  PAGERANK ITERATIONS 20 DAMPING 0.85\n"
           "  SHOW NODES | SHOW EDGES | SHOW STATS\n"
           "  SAVE \"data/sample.graphforge\" | LOAD \"data/sample.graphforge\"\n"
           "  CLEAR | HELP | EXIT";
}

} // namespace graphforge
