#include "algo/ranking.hpp"

#include <algorithm>
#include <unordered_map>

namespace graphforge {

std::vector<PageRankEntry> pagerank(const Graph& graph, int iterations, double damping) {
    std::vector<std::uint64_t> ids = graph.all_node_ids();
    std::vector<PageRankEntry> result;
    if (ids.empty()) {
        return result;
    }
    if (iterations <= 0) {
        iterations = 20;
    }
    if (damping <= 0.0 || damping >= 1.0) {
        damping = 0.85;
    }

    const double n = static_cast<double>(ids.size());
    std::unordered_map<std::uint64_t, double> rank;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        rank[ids[i]] = 1.0 / n;
    }

    for (int iter = 0; iter < iterations; ++iter) {
        std::unordered_map<std::uint64_t, double> next;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            next[ids[i]] = (1.0 - damping) / n;
        }

        double dangling_mass = 0.0;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            std::uint64_t node_id = ids[i];
            std::vector<std::uint64_t> out_edges = graph.get_out_edges(node_id);
            if (out_edges.empty()) {
                dangling_mass += rank[node_id];
                continue;
            }
            double share = rank[node_id] / static_cast<double>(out_edges.size());
            for (std::size_t e = 0; e < out_edges.size(); ++e) {
                Result<const Edge*> edge = graph.get_edge(out_edges[e]);
                if (edge.is_ok()) {
                    next[edge.value()->target] += damping * share;
                }
            }
        }

        double redistributed = damping * dangling_mass / n;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            next[ids[i]] += redistributed;
        }
        rank = next;
    }

    for (std::size_t i = 0; i < ids.size(); ++i) {
        PageRankEntry entry;
        entry.node_id = ids[i];
        entry.score = rank[ids[i]];
        result.push_back(entry);
    }

    std::sort(result.begin(), result.end(), [](const PageRankEntry& lhs, const PageRankEntry& rhs) {
        if (lhs.score == rhs.score) {
            return lhs.node_id < rhs.node_id;
        }
        return lhs.score > rhs.score;
    });
    return result;
}

} // namespace graphforge

