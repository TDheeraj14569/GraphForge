#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "core/edge.hpp"
#include "core/node.hpp"
#include "utils/result.hpp"

namespace graphforge {

enum class Direction {
    OUT,
    IN,
    BOTH
};

class Graph {
public:
    Graph();

    Result<std::uint64_t> add_node(const std::string& label,
                                   const std::unordered_map<std::string, PropertyValue>& properties);
    Result<std::uint64_t> add_node_with_id(std::uint64_t id,
                                           const std::string& label,
                                           const std::unordered_map<std::string, PropertyValue>& properties);

    Result<std::uint64_t> add_edge(std::uint64_t source,
                                   std::uint64_t target,
                                   const std::string& type,
                                   const std::unordered_map<std::string, PropertyValue>& properties);
    Result<std::uint64_t> add_edge_with_id(std::uint64_t id,
                                           std::uint64_t source,
                                           std::uint64_t target,
                                           const std::string& type,
                                           const std::unordered_map<std::string, PropertyValue>& properties);

    Result<const Node*> get_node(std::uint64_t id) const;
    Result<Node*> get_node(std::uint64_t id);
    Result<const Edge*> get_edge(std::uint64_t id) const;
    Result<Edge*> get_edge(std::uint64_t id);

    Result<void> remove_node(std::uint64_t id);
    Result<void> remove_edge(std::uint64_t id);

    std::vector<std::uint64_t> get_nodes_by_label(const std::string& label) const;
    std::vector<std::uint64_t> get_out_edges(std::uint64_t node_id) const;
    std::vector<std::uint64_t> get_in_edges(std::uint64_t node_id) const;
    std::vector<std::uint64_t> get_neighbors(std::uint64_t node_id,
                                             Direction direction,
                                             const std::string& edge_type = "") const;

    Result<void> set_node_property(std::uint64_t node_id,
                                   const std::string& key,
                                   const PropertyValue& value);
    Result<void> set_edge_property(std::uint64_t edge_id,
                                   const std::string& key,
                                   const PropertyValue& value);

    std::size_t node_count() const;
    std::size_t edge_count() const;
    std::unordered_map<std::string, std::size_t> label_counts() const;
    std::unordered_map<std::string, std::size_t> edge_type_counts() const;

    std::vector<std::uint64_t> all_node_ids() const;
    std::vector<std::uint64_t> all_edge_ids() const;

    void clear();

    const std::unordered_map<std::uint64_t, Node>& nodes() const;
    const std::unordered_map<std::uint64_t, Edge>& edges() const;

    std::uint64_t next_node_id() const;
    std::uint64_t next_edge_id() const;
    void set_next_ids(std::uint64_t next_node_id, std::uint64_t next_edge_id);

private:
    void add_to_label_index(const std::string& label, std::uint64_t node_id);
    void remove_from_label_index(const std::string& label, std::uint64_t node_id);
    static void erase_id(std::vector<std::uint64_t>& values, std::uint64_t id);

    std::unordered_map<std::uint64_t, Node> nodes_;
    std::unordered_map<std::uint64_t, Edge> edges_;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> adj_out_;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>> adj_in_;
    std::unordered_map<std::string, std::vector<std::uint64_t>> label_index_;
    std::uint64_t next_node_id_;
    std::uint64_t next_edge_id_;
};

} // namespace graphforge

