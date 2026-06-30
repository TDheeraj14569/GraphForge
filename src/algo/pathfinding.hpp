#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/graph.hpp"
#include "utils/result.hpp"

namespace graphforge {

struct ShortestPathResult {
    std::vector<std::uint64_t> path;
    double distance;

    ShortestPathResult() : path(), distance(0.0) {}
};

Result<ShortestPathResult> dijkstra_shortest_path(const Graph& graph,
                                                  std::uint64_t source,
                                                  std::uint64_t target,
                                                  const std::string& weight_property);

} // namespace graphforge

