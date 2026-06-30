#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include "core/property.hpp"

namespace graphforge {

struct Edge {
    std::uint64_t id;
    std::uint64_t source;
    std::uint64_t target;
    std::string type;
    std::unordered_map<std::string, PropertyValue> properties;

    Edge() : id(0), source(0), target(0), type(), properties() {}

    Edge(std::uint64_t edge_id,
         std::uint64_t edge_source,
         std::uint64_t edge_target,
         const std::string& edge_type,
         const std::unordered_map<std::string, PropertyValue>& edge_properties)
        : id(edge_id),
          source(edge_source),
          target(edge_target),
          type(edge_type),
          properties(edge_properties) {}
};

} // namespace graphforge

