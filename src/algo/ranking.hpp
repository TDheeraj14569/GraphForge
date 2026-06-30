#pragma once

#include <cstdint>
#include <vector>

#include "core/graph.hpp"

namespace graphforge {

struct PageRankEntry {
    std::uint64_t node_id;
    double score;
};

std::vector<PageRankEntry> pagerank(const Graph& graph, int iterations, double damping);

} // namespace graphforge

