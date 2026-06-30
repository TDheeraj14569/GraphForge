#pragma once

#include <string>

#include "core/graph.hpp"
#include "utils/result.hpp"

namespace graphforge {

class StorageEngine {
public:
    static Result<void> save_graph(const Graph& graph, const std::string& filename);
    static Result<Graph> load_graph(const std::string& filename);
};

} // namespace graphforge

