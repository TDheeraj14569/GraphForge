#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>

#include "core/property.hpp"

namespace graphforge {

struct Node {
    std::uint64_t id;
    std::string label;
    std::unordered_map<std::string, PropertyValue> properties;

    Node() : id(0), label(), properties() {}

    Node(std::uint64_t node_id,
         const std::string& node_label,
         const std::unordered_map<std::string, PropertyValue>& node_properties)
        : id(node_id), label(node_label), properties(node_properties) {}
};

} // namespace graphforge

