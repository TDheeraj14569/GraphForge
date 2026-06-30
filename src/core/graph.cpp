#include "core/graph.hpp"

#include <algorithm>
#include <set>

namespace graphforge {

Graph::Graph() : next_node_id_(1), next_edge_id_(1) {}

Result<std::uint64_t> Graph::add_node(
    const std::string& label,
    const std::unordered_map<std::string, PropertyValue>& properties) {
    std::uint64_t id = next_node_id_++;
    nodes_[id] = Node(id, label, properties);
    add_to_label_index(label, id);
    return Result<std::uint64_t>::ok(id);
}

Result<std::uint64_t> Graph::add_node_with_id(
    std::uint64_t id,
    const std::string& label,
    const std::unordered_map<std::string, PropertyValue>& properties) {
    if (id == 0) {
        return Result<std::uint64_t>::error("node id 0 is reserved");
    }
    if (nodes_.find(id) != nodes_.end()) {
        return Result<std::uint64_t>::error("node id already exists");
    }
    nodes_[id] = Node(id, label, properties);
    add_to_label_index(label, id);
    if (id >= next_node_id_) {
        next_node_id_ = id + 1;
    }
    return Result<std::uint64_t>::ok(id);
}

Result<std::uint64_t> Graph::add_edge(
    std::uint64_t source,
    std::uint64_t target,
    const std::string& type,
    const std::unordered_map<std::string, PropertyValue>& properties) {
    std::uint64_t id = next_edge_id_++;
    Result<std::uint64_t> added = add_edge_with_id(id, source, target, type, properties);
    if (added.is_error()) {
        --next_edge_id_;
    }
    return added;
}

Result<std::uint64_t> Graph::add_edge_with_id(
    std::uint64_t id,
    std::uint64_t source,
    std::uint64_t target,
    const std::string& type,
    const std::unordered_map<std::string, PropertyValue>& properties) {
    if (id == 0) {
        return Result<std::uint64_t>::error("edge id 0 is reserved");
    }
    if (edges_.find(id) != edges_.end()) {
        return Result<std::uint64_t>::error("edge id already exists");
    }
    if (nodes_.find(source) == nodes_.end()) {
        return Result<std::uint64_t>::error("source node does not exist");
    }
    if (nodes_.find(target) == nodes_.end()) {
        return Result<std::uint64_t>::error("target node does not exist");
    }
    edges_[id] = Edge(id, source, target, type, properties);
    adj_out_[source].push_back(id);
    adj_in_[target].push_back(id);
    if (id >= next_edge_id_) {
        next_edge_id_ = id + 1;
    }
    return Result<std::uint64_t>::ok(id);
}

Result<const Node*> Graph::get_node(std::uint64_t id) const {
    std::unordered_map<std::uint64_t, Node>::const_iterator it = nodes_.find(id);
    if (it == nodes_.end()) {
        return Result<const Node*>::error("node not found");
    }
    return Result<const Node*>::ok(&it->second);
}

Result<Node*> Graph::get_node(std::uint64_t id) {
    std::unordered_map<std::uint64_t, Node>::iterator it = nodes_.find(id);
    if (it == nodes_.end()) {
        return Result<Node*>::error("node not found");
    }
    return Result<Node*>::ok(&it->second);
}

Result<const Edge*> Graph::get_edge(std::uint64_t id) const {
    std::unordered_map<std::uint64_t, Edge>::const_iterator it = edges_.find(id);
    if (it == edges_.end()) {
        return Result<const Edge*>::error("edge not found");
    }
    return Result<const Edge*>::ok(&it->second);
}

Result<Edge*> Graph::get_edge(std::uint64_t id) {
    std::unordered_map<std::uint64_t, Edge>::iterator it = edges_.find(id);
    if (it == edges_.end()) {
        return Result<Edge*>::error("edge not found");
    }
    return Result<Edge*>::ok(&it->second);
}

Result<void> Graph::remove_node(std::uint64_t id) {
    std::unordered_map<std::uint64_t, Node>::iterator node_it = nodes_.find(id);
    if (node_it == nodes_.end()) {
        return Result<void>::error("node not found");
    }

    std::set<std::uint64_t> edge_ids;
    std::vector<std::uint64_t> out_edges = get_out_edges(id);
    std::vector<std::uint64_t> in_edges = get_in_edges(id);
    edge_ids.insert(out_edges.begin(), out_edges.end());
    edge_ids.insert(in_edges.begin(), in_edges.end());
    for (std::set<std::uint64_t>::const_iterator it = edge_ids.begin(); it != edge_ids.end(); ++it) {
        Result<void> removed = remove_edge(*it);
        if (removed.is_error()) {
            return removed;
        }
    }

    remove_from_label_index(node_it->second.label, id);
    nodes_.erase(node_it);
    adj_out_.erase(id);
    adj_in_.erase(id);
    return Result<void>::ok();
}

Result<void> Graph::remove_edge(std::uint64_t id) {
    std::unordered_map<std::uint64_t, Edge>::iterator edge_it = edges_.find(id);
    if (edge_it == edges_.end()) {
        return Result<void>::error("edge not found");
    }
    erase_id(adj_out_[edge_it->second.source], id);
    erase_id(adj_in_[edge_it->second.target], id);
    edges_.erase(edge_it);
    return Result<void>::ok();
}

std::vector<std::uint64_t> Graph::get_nodes_by_label(const std::string& label) const {
    std::vector<std::uint64_t> result;
    std::unordered_map<std::string, std::vector<std::uint64_t>>::const_iterator it = label_index_.find(label);
    if (it != label_index_.end()) {
        result = it->second;
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::uint64_t> Graph::get_out_edges(std::uint64_t node_id) const {
    std::vector<std::uint64_t> result;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>::const_iterator it = adj_out_.find(node_id);
    if (it != adj_out_.end()) {
        result = it->second;
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::uint64_t> Graph::get_in_edges(std::uint64_t node_id) const {
    std::vector<std::uint64_t> result;
    std::unordered_map<std::uint64_t, std::vector<std::uint64_t>>::const_iterator it = adj_in_.find(node_id);
    if (it != adj_in_.end()) {
        result = it->second;
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::uint64_t> Graph::get_neighbors(
    std::uint64_t node_id,
    Direction direction,
    const std::string& edge_type) const {
    std::vector<std::uint64_t> neighbors;
    if (direction == Direction::OUT || direction == Direction::BOTH) {
        std::vector<std::uint64_t> edges = get_out_edges(node_id);
        for (std::size_t i = 0; i < edges.size(); ++i) {
            std::unordered_map<std::uint64_t, Edge>::const_iterator edge_it = edges_.find(edges[i]);
            if (edge_it != edges_.end() && (edge_type.empty() || edge_it->second.type == edge_type)) {
                neighbors.push_back(edge_it->second.target);
            }
        }
    }
    if (direction == Direction::IN || direction == Direction::BOTH) {
        std::vector<std::uint64_t> edges = get_in_edges(node_id);
        for (std::size_t i = 0; i < edges.size(); ++i) {
            std::unordered_map<std::uint64_t, Edge>::const_iterator edge_it = edges_.find(edges[i]);
            if (edge_it != edges_.end() && (edge_type.empty() || edge_it->second.type == edge_type)) {
                neighbors.push_back(edge_it->second.source);
            }
        }
    }
    return neighbors;
}

Result<void> Graph::set_node_property(std::uint64_t node_id,
                                      const std::string& key,
                                      const PropertyValue& value) {
    Result<Node*> node = get_node(node_id);
    if (node.is_error()) {
        return Result<void>::error(node.error());
    }
    node.value()->properties[key] = value;
    return Result<void>::ok();
}

Result<void> Graph::set_edge_property(std::uint64_t edge_id,
                                      const std::string& key,
                                      const PropertyValue& value) {
    Result<Edge*> edge = get_edge(edge_id);
    if (edge.is_error()) {
        return Result<void>::error(edge.error());
    }
    edge.value()->properties[key] = value;
    return Result<void>::ok();
}

std::size_t Graph::node_count() const {
    return nodes_.size();
}

std::size_t Graph::edge_count() const {
    return edges_.size();
}

std::unordered_map<std::string, std::size_t> Graph::label_counts() const {
    std::unordered_map<std::string, std::size_t> counts;
    for (std::unordered_map<std::string, std::vector<std::uint64_t>>::const_iterator it = label_index_.begin();
         it != label_index_.end();
         ++it) {
        counts[it->first] = it->second.size();
    }
    return counts;
}

std::unordered_map<std::string, std::size_t> Graph::edge_type_counts() const {
    std::unordered_map<std::string, std::size_t> counts;
    for (std::unordered_map<std::uint64_t, Edge>::const_iterator it = edges_.begin(); it != edges_.end(); ++it) {
        counts[it->second.type] += 1;
    }
    return counts;
}

std::vector<std::uint64_t> Graph::all_node_ids() const {
    std::vector<std::uint64_t> ids;
    for (std::unordered_map<std::uint64_t, Node>::const_iterator it = nodes_.begin(); it != nodes_.end(); ++it) {
        ids.push_back(it->first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<std::uint64_t> Graph::all_edge_ids() const {
    std::vector<std::uint64_t> ids;
    for (std::unordered_map<std::uint64_t, Edge>::const_iterator it = edges_.begin(); it != edges_.end(); ++it) {
        ids.push_back(it->first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

void Graph::clear() {
    nodes_.clear();
    edges_.clear();
    adj_out_.clear();
    adj_in_.clear();
    label_index_.clear();
    next_node_id_ = 1;
    next_edge_id_ = 1;
}

const std::unordered_map<std::uint64_t, Node>& Graph::nodes() const {
    return nodes_;
}

const std::unordered_map<std::uint64_t, Edge>& Graph::edges() const {
    return edges_;
}

std::uint64_t Graph::next_node_id() const {
    return next_node_id_;
}

std::uint64_t Graph::next_edge_id() const {
    return next_edge_id_;
}

void Graph::set_next_ids(std::uint64_t next_node_id, std::uint64_t next_edge_id) {
    next_node_id_ = next_node_id == 0 ? 1 : next_node_id;
    next_edge_id_ = next_edge_id == 0 ? 1 : next_edge_id;
}

void Graph::add_to_label_index(const std::string& label, std::uint64_t node_id) {
    label_index_[label].push_back(node_id);
}

void Graph::remove_from_label_index(const std::string& label, std::uint64_t node_id) {
    std::unordered_map<std::string, std::vector<std::uint64_t>>::iterator it = label_index_.find(label);
    if (it == label_index_.end()) {
        return;
    }
    erase_id(it->second, node_id);
    if (it->second.empty()) {
        label_index_.erase(it);
    }
}

void Graph::erase_id(std::vector<std::uint64_t>& values, std::uint64_t id) {
    values.erase(std::remove(values.begin(), values.end(), id), values.end());
}

} // namespace graphforge

