#include <cstdio>
#include <fstream>

#include "storage/storage_engine.hpp"

namespace {

using namespace graphforge;

const char* kStorageFile = "data/test_storage.graphforge";
const char* kBadFile = "data/bad_storage.graphforge";

Graph storage_sample_graph() {
    Graph graph;
    std::unordered_map<std::string, PropertyValue> alice;
    alice["name"] = PropertyValue::string_value("Alice");
    alice["age"] = PropertyValue::int_value(25);
    alice["score"] = PropertyValue::double_value(8.5);
    alice["active"] = PropertyValue::bool_value(true);
    graph.add_node("Person", alice);
    graph.add_node("Person", {{"name", PropertyValue::string_value("Bob")}});
    graph.add_edge(1, 2, "FOLLOWS", {{"since", PropertyValue::int_value(2021)}});
    return graph;
}

void register_storage_tests(std::vector<TestCase>& tests) {
    tests.push_back({"storage saves and loads empty graph", []() {
                         std::remove(kStorageFile);
                         Graph graph;
                         Result<void> saved = StorageEngine::save_graph(graph, kStorageFile);
                         Result<Graph> loaded = StorageEngine::load_graph(kStorageFile);
                         bool ok = true;
                         ok &= expect(saved.is_ok(), "empty graph save should work");
                         ok &= expect(loaded.is_ok(), "empty graph load should work");
                         ok &= expect(loaded.value().node_count() == 0, "loaded graph should be empty");
                         std::remove(kStorageFile);
                         return ok;
                     }});

    tests.push_back({"storage preserves all property types", []() {
                         std::remove(kStorageFile);
                         Graph graph = storage_sample_graph();
                         StorageEngine::save_graph(graph, kStorageFile);
                         Result<Graph> loaded = StorageEngine::load_graph(kStorageFile);
                         bool ok = true;
                         ok &= expect(loaded.is_ok(), "load should work");
                         const Graph& loaded_graph = loaded.value();
                         Result<const Node*> node = loaded_graph.get_node(1);
                         ok &= expect(node.is_ok(), "node id 1 should exist");
                         ok &= expect(node.value()->properties.find("name")->second.to_string() == "Alice",
                                      "string property");
                         ok &= expect(node.value()->properties.find("age")->second.as_int() == 25,
                                      "integer property");
                         ok &= expect(approx(node.value()->properties.find("score")->second.as_double(), 8.5, 1e-9),
                                      "double property");
                         ok &= expect(node.value()->properties.find("active")->second.as_bool(), "bool property");
                         std::remove(kStorageFile);
                         return ok;
                     }});

    tests.push_back({"storage preserves counts and ids", []() {
                         std::remove(kStorageFile);
                         Graph graph = storage_sample_graph();
                         StorageEngine::save_graph(graph, kStorageFile);
                         Result<Graph> loaded = StorageEngine::load_graph(kStorageFile);
                         bool ok = true;
                         ok &= expect(loaded.is_ok(), "load should work");
                         ok &= expect(loaded.value().node_count() == 2, "node count");
                         ok &= expect(loaded.value().edge_count() == 1, "edge count");
                         ok &= expect(loaded.value().get_edge(1).value()->source == 1, "edge source id");
                         ok &= expect(loaded.value().get_edge(1).value()->target == 2, "edge target id");
                         std::remove(kStorageFile);
                         return ok;
                     }});

    tests.push_back({"storage preserves next ids after load", []() {
                         std::remove(kStorageFile);
                         Graph graph = storage_sample_graph();
                         StorageEngine::save_graph(graph, kStorageFile);
                         Result<Graph> loaded = StorageEngine::load_graph(kStorageFile);
                         Result<std::uint64_t> new_node =
                             loaded.value().add_node("Person", {{"name", PropertyValue::string_value("Charlie")}});
                         bool ok = true;
                         ok &= expect(loaded.is_ok(), "load should work");
                         ok &= expect(new_node.value() == 3, "next node id should continue at 3");
                         Result<std::uint64_t> new_edge = loaded.value().add_edge(2, 3, "FOLLOWS", {});
                         ok &= expect(new_edge.value() == 2, "next edge id should continue at 2");
                         std::remove(kStorageFile);
                         return ok;
                     }});

    tests.push_back({"storage rejects bad magic bytes", []() {
                         std::ofstream out(kBadFile, std::ios::binary);
                         out << "NOPE";
                         out.close();
                         Result<Graph> loaded = StorageEngine::load_graph(kBadFile);
                         std::remove(kBadFile);
                         return expect(loaded.is_error() && contains_text(loaded.error(), "bad magic"),
                                       "bad magic should error");
                     }});

    tests.push_back({"storage reports missing file", []() {
                         std::remove("data/missing.graphforge");
                         Result<Graph> loaded = StorageEngine::load_graph("data/missing.graphforge");
                         return expect(loaded.is_error() && contains_text(loaded.error(), "could not open"),
                                       "missing file should error");
                     }});

    tests.push_back({"storage rebuilds adjacency indexes on load", []() {
                         std::remove(kStorageFile);
                         Graph graph = storage_sample_graph();
                         StorageEngine::save_graph(graph, kStorageFile);
                         Result<Graph> loaded = StorageEngine::load_graph(kStorageFile);
                         bool ok = true;
                         ok &= expect(loaded.is_ok(), "load should work");
                         ok &= expect(loaded.value().get_out_edges(1).size() == 1, "out index rebuilt");
                         ok &= expect(loaded.value().get_in_edges(2).size() == 1, "in index rebuilt");
                         ok &= expect(loaded.value().get_nodes_by_label("Person").size() == 2, "label index rebuilt");
                         std::remove(kStorageFile);
                         return ok;
                     }});
}

} // namespace
