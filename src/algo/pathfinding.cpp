#include "algo/pathfinding.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <set>
#include <unordered_map>
#include <utility>

namespace graphforge {

namespace {

struct QueueEntry {
    double distance;
    std::uint64_t node_id;
};

struct QueueCompare {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const {
        if (std::fabs(lhs.distance - rhs.distance) > 1e-9) {
            return lhs.distance > rhs.distance;
        }
        return lhs.node_id > rhs.node_id;
    }
};

bool lexicographically_better(const std::vector<std::uint64_t>& candidate,
                              const std::vector<std::uint64_t>& current) {
    if (current.empty()) {
        return true;
    }
    return std::lexicographical_compare(candidate.begin(), candidate.end(),
                                        current.begin(), current.end());
}

Result<double> edge_weight(const Edge& edge, const std::string& weight_property) {
    std::unordered_map<std::string, PropertyValue>::const_iterator it = edge.properties.find(weight_property);
    if (it == edge.properties.end()) {
        return Result<double>::ok(1.0);
    }
    if (!it->second.is_numeric()) {
        return Result<double>::error("edge weight is not numeric");
    }
    double weight = it->second.numeric_value();
    if (weight < 0.0) {
        return Result<double>::error("negative edge weight is not allowed");
    }
    return Result<double>::ok(weight);
}

} // namespace

Result<ShortestPathResult> dijkstra_shortest_path(const Graph& graph,
                                                  std::uint64_t source,
                                                  std::uint64_t target,
                                                  const std::string& weight_property) {
    if (graph.get_node(source).is_error()) {
        return Result<ShortestPathResult>::error("source node not found");
    }
    if (graph.get_node(target).is_error()) {
        return Result<ShortestPathResult>::error("target node not found");
    }

    const double inf = std::numeric_limits<double>::infinity();
    std::unordered_map<std::uint64_t, double> dist;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> best_paths;
    std::vector<std::uint64_t> ids = graph.all_node_ids();
    for (std::size_t i = 0; i < ids.size(); ++i) {
        dist[ids[i]] = inf;
    }

    dist[source] = 0.0;
    best_paths[source].push_back(source);
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, QueueCompare> pq;
    QueueEntry start;
    start.distance = 0.0;
    start.node_id = source;
    pq.push(start);

    while (!pq.empty()) {
        QueueEntry curr = pq.top();
        pq.pop();
        if (curr.distance > dist[curr.node_id] + 1e-9) {
            continue;
        }

        std::vector<std::uint64_t> edge_ids = graph.get_out_edges(curr.node_id);
        std::sort(edge_ids.begin(), edge_ids.end());
        for (std::size_t i = 0; i < edge_ids.size(); ++i) {
            Result<const Edge*> edge_result = graph.get_edge(edge_ids[i]);
            if (edge_result.is_error()) {
                continue;
            }
            const Edge& edge = *edge_result.value();
            Result<double> weight = edge_weight(edge, weight_property);
            if (weight.is_error()) {
                return Result<ShortestPathResult>::error(weight.error());
            }

            double alt = dist[curr.node_id] + weight.value();
            std::vector<std::uint64_t> candidate_path = best_paths[curr.node_id];
            candidate_path.push_back(edge.target);
            bool better_distance = alt + 1e-9 < dist[edge.target];
            bool equal_better_path = std::fabs(alt - dist[edge.target]) < 1e-9 &&
                                     lexicographically_better(candidate_path, best_paths[edge.target]);
            if (better_distance || equal_better_path) {
                dist[edge.target] = alt;
                best_paths[edge.target] = candidate_path;
                QueueEntry next;
                next.distance = alt;
                next.node_id = edge.target;
                pq.push(next);
            }
        }
    }

    if (dist[target] == inf || best_paths[target].empty()) {
        return Result<ShortestPathResult>::error("no path found");
    }

    ShortestPathResult result;
    result.distance = dist[target];
    result.path = best_paths[target];
    return Result<ShortestPathResult>::ok(result);
}

} // namespace graphforge

