#include "storage/storage_engine.hpp"

#include <algorithm>
#include <fstream>
#include <vector>

#include "storage/serializer.hpp"

namespace graphforge {

namespace {

const char kMagic[4] = {'G', 'F', 'D', 'B'};
const std::uint32_t kVersion = 1;

std::vector<std::string> sorted_property_keys(
    const std::unordered_map<std::string, PropertyValue>& properties) {
    std::vector<std::string> keys;
    for (std::unordered_map<std::string, PropertyValue>::const_iterator it = properties.begin();
         it != properties.end();
         ++it) {
        keys.push_back(it->first);
    }
    std::sort(keys.begin(), keys.end());
    return keys;
}

bool write_properties(std::ostream& out,
                      const std::unordered_map<std::string, PropertyValue>& properties) {
    if (!Serializer::write_uint64(out, static_cast<std::uint64_t>(properties.size()))) {
        return false;
    }
    std::vector<std::string> keys = sorted_property_keys(properties);
    for (std::size_t i = 0; i < keys.size(); ++i) {
        std::unordered_map<std::string, PropertyValue>::const_iterator prop_it = properties.find(keys[i]);
        if (!Serializer::write_string(out, keys[i]) ||
            !Serializer::write_property(out, prop_it->second)) {
            return false;
        }
    }
    return true;
}

bool read_properties(std::istream& in,
                     std::unordered_map<std::string, PropertyValue>& properties) {
    std::uint64_t count = 0;
    if (!Serializer::read_uint64(in, count)) {
        return false;
    }
    if (count > 1000000ULL) {
        return false;
    }
    for (std::uint64_t i = 0; i < count; ++i) {
        std::string key;
        PropertyValue value;
        if (!Serializer::read_string(in, key) || !Serializer::read_property(in, value)) {
            return false;
        }
        properties[key] = value;
    }
    return true;
}

} // namespace

Result<void> StorageEngine::save_graph(const Graph& graph, const std::string& filename) {
    std::ofstream out(filename.c_str(), std::ios::binary);
    if (!out) {
        return Result<void>::error("could not open file for writing: " + filename);
    }

    out.write(kMagic, 4);
    if (!Serializer::write_uint32(out, kVersion) ||
        !Serializer::write_uint64(out, graph.next_node_id()) ||
        !Serializer::write_uint64(out, graph.next_edge_id()) ||
        !Serializer::write_uint64(out, static_cast<std::uint64_t>(graph.node_count())) ||
        !Serializer::write_uint64(out, static_cast<std::uint64_t>(graph.edge_count()))) {
        return Result<void>::error("failed to write graph header");
    }

    std::vector<std::uint64_t> node_ids = graph.all_node_ids();
    for (std::size_t i = 0; i < node_ids.size(); ++i) {
        Result<const Node*> node = graph.get_node(node_ids[i]);
        if (node.is_error()) {
            return Result<void>::error(node.error());
        }
        if (!Serializer::write_uint64(out, node.value()->id) ||
            !Serializer::write_string(out, node.value()->label) ||
            !write_properties(out, node.value()->properties)) {
            return Result<void>::error("failed to write node");
        }
    }

    std::vector<std::uint64_t> edge_ids = graph.all_edge_ids();
    for (std::size_t i = 0; i < edge_ids.size(); ++i) {
        Result<const Edge*> edge = graph.get_edge(edge_ids[i]);
        if (edge.is_error()) {
            return Result<void>::error(edge.error());
        }
        if (!Serializer::write_uint64(out, edge.value()->id) ||
            !Serializer::write_uint64(out, edge.value()->source) ||
            !Serializer::write_uint64(out, edge.value()->target) ||
            !Serializer::write_string(out, edge.value()->type) ||
            !write_properties(out, edge.value()->properties)) {
            return Result<void>::error("failed to write edge");
        }
    }

    return out.good() ? Result<void>::ok()
                      : Result<void>::error("failed while writing graph file");
}

Result<Graph> StorageEngine::load_graph(const std::string& filename) {
    std::ifstream in(filename.c_str(), std::ios::binary);
    if (!in) {
        return Result<Graph>::error("could not open file for reading: " + filename);
    }

    char magic[4] = {'\0', '\0', '\0', '\0'};
    in.read(magic, 4);
    if (!in.good() || !std::equal(magic, magic + 4, kMagic)) {
        return Result<Graph>::error("invalid graph file: bad magic bytes");
    }

    std::uint32_t version = 0;
    std::uint64_t next_node_id = 1;
    std::uint64_t next_edge_id = 1;
    std::uint64_t node_count = 0;
    std::uint64_t edge_count = 0;
    if (!Serializer::read_uint32(in, version) ||
        !Serializer::read_uint64(in, next_node_id) ||
        !Serializer::read_uint64(in, next_edge_id) ||
        !Serializer::read_uint64(in, node_count) ||
        !Serializer::read_uint64(in, edge_count)) {
        return Result<Graph>::error("invalid graph file: incomplete header");
    }
    if (version != kVersion) {
        return Result<Graph>::error("unsupported graph file version");
    }

    Graph graph;
    for (std::uint64_t i = 0; i < node_count; ++i) {
        std::uint64_t id = 0;
        std::string label;
        std::unordered_map<std::string, PropertyValue> properties;
        if (!Serializer::read_uint64(in, id) ||
            !Serializer::read_string(in, label) ||
            !read_properties(in, properties)) {
            return Result<Graph>::error("invalid graph file: failed to read node");
        }
        Result<std::uint64_t> added = graph.add_node_with_id(id, label, properties);
        if (added.is_error()) {
            return Result<Graph>::error("invalid graph file: " + added.error());
        }
    }

    for (std::uint64_t i = 0; i < edge_count; ++i) {
        std::uint64_t id = 0;
        std::uint64_t source = 0;
        std::uint64_t target = 0;
        std::string type;
        std::unordered_map<std::string, PropertyValue> properties;
        if (!Serializer::read_uint64(in, id) ||
            !Serializer::read_uint64(in, source) ||
            !Serializer::read_uint64(in, target) ||
            !Serializer::read_string(in, type) ||
            !read_properties(in, properties)) {
            return Result<Graph>::error("invalid graph file: failed to read edge");
        }
        Result<std::uint64_t> added = graph.add_edge_with_id(id, source, target, type, properties);
        if (added.is_error()) {
            return Result<Graph>::error("invalid graph file: " + added.error());
        }
    }

    graph.set_next_ids(next_node_id, next_edge_id);
    return Result<Graph>::ok(graph);
}

} // namespace graphforge

