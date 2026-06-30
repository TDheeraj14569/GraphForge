#pragma once

#include <cstdint>
#include <vector>

#include "core/graph.hpp"

namespace graphforge {

struct BfsEntry {
    std::uint64_t node_id;
    int depth;
};

struct DfsEntry {
    std::uint64_t node_id;
    int discovery_time;
    int finish_time;
};

std::vector<BfsEntry> breadth_first_search(const Graph& graph,
                                           std::uint64_t start_node,
                                           int max_depth);
std::vector<DfsEntry> depth_first_search_recursive(const Graph& graph,
                                                   std::uint64_t start_node,
                                                   int max_depth);
std::vector<std::uint64_t> depth_first_search_iterative(const Graph& graph,
                                                        std::uint64_t start_node,
                                                        int max_depth);

} // namespace graphforge

