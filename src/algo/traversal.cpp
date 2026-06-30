#include "algo/traversal.hpp"

#include <algorithm>
#include <queue>
#include <set>
#include <utility>

namespace graphforge {

std::vector<BfsEntry> breadth_first_search(const Graph& graph,
                                           std::uint64_t start_node,
                                           int max_depth) {
    std::vector<BfsEntry> order;
    if (graph.get_node(start_node).is_error()) {
        return order;
    }

    std::set<std::uint64_t> visited;
    std::queue<std::pair<std::uint64_t, int>> queue;
    visited.insert(start_node);
    queue.push(std::make_pair(start_node, 0));

    while (!queue.empty()) {
        std::uint64_t node_id = queue.front().first;
        int depth = queue.front().second;
        queue.pop();
        BfsEntry entry;
        entry.node_id = node_id;
        entry.depth = depth;
        order.push_back(entry);

        if (max_depth >= 0 && depth >= max_depth) {
            continue;
        }

        std::vector<std::uint64_t> edge_ids = graph.get_out_edges(node_id);
        // sorting edge ids keeps traversal deterministic across hash-map layouts
        std::sort(edge_ids.begin(), edge_ids.end());
        for (std::size_t i = 0; i < edge_ids.size(); ++i) {
            Result<const Edge*> edge = graph.get_edge(edge_ids[i]);
            if (edge.is_error()) {
                continue;
            }
            std::uint64_t next = edge.value()->target;
            if (visited.find(next) == visited.end()) {
                visited.insert(next);
                queue.push(std::make_pair(next, depth + 1));
            }
        }
    }

    return order;
}

namespace {

void dfs_visit(const Graph& graph,
               std::uint64_t node_id,
               int depth,
               int max_depth,
               std::set<std::uint64_t>& visited,
               int& time,
               std::vector<DfsEntry>& entries) {
    visited.insert(node_id);
    DfsEntry entry;
    entry.node_id = node_id;
    entry.discovery_time = ++time;
    entry.finish_time = 0;
    entries.push_back(entry);
    std::size_t entry_index = entries.size() - 1;

    if (max_depth < 0 || depth < max_depth) {
        std::vector<std::uint64_t> edge_ids = graph.get_out_edges(node_id);
        std::sort(edge_ids.begin(), edge_ids.end());
        for (std::size_t i = 0; i < edge_ids.size(); ++i) {
            Result<const Edge*> edge = graph.get_edge(edge_ids[i]);
            if (edge.is_error()) {
                continue;
            }
            std::uint64_t next = edge.value()->target;
            if (visited.find(next) == visited.end()) {
                dfs_visit(graph, next, depth + 1, max_depth, visited, time, entries);
            }
        }
    }

    entries[entry_index].finish_time = ++time;
}

} // namespace

std::vector<DfsEntry> depth_first_search_recursive(const Graph& graph,
                                                   std::uint64_t start_node,
                                                   int max_depth) {
    std::vector<DfsEntry> entries;
    if (graph.get_node(start_node).is_error()) {
        return entries;
    }
    std::set<std::uint64_t> visited;
    int time = 0;
    dfs_visit(graph, start_node, 0, max_depth, visited, time, entries);
    return entries;
}

std::vector<std::uint64_t> depth_first_search_iterative(const Graph& graph,
                                                        std::uint64_t start_node,
                                                        int max_depth) {
    std::vector<std::uint64_t> order;
    if (graph.get_node(start_node).is_error()) {
        return order;
    }

    std::set<std::uint64_t> visited;
    std::vector<std::pair<std::uint64_t, int>> stack;
    stack.push_back(std::make_pair(start_node, 0));

    while (!stack.empty()) {
        std::uint64_t node_id = stack.back().first;
        int depth = stack.back().second;
        stack.pop_back();
        if (visited.find(node_id) != visited.end()) {
            continue;
        }
        visited.insert(node_id);
        order.push_back(node_id);

        if (max_depth >= 0 && depth >= max_depth) {
            continue;
        }

        std::vector<std::uint64_t> edge_ids = graph.get_out_edges(node_id);
        std::sort(edge_ids.begin(), edge_ids.end(), std::greater<std::uint64_t>());
        for (std::size_t i = 0; i < edge_ids.size(); ++i) {
            Result<const Edge*> edge = graph.get_edge(edge_ids[i]);
            if (edge.is_ok() && visited.find(edge.value()->target) == visited.end()) {
                stack.push_back(std::make_pair(edge.value()->target, depth + 1));
            }
        }
    }

    return order;
}

} // namespace graphforge

