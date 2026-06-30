#include <unordered_map>

#include "core/graph.hpp"

namespace {

using namespace graphforge;

std::unordered_map<std::string, PropertyValue> person_props(const std::string& name, int age) {
    std::unordered_map<std::string, PropertyValue> props;
    props["name"] = PropertyValue::string_value(name);
    props["age"] = PropertyValue::int_value(age);
    return props;
}

void register_graph_tests(std::vector<TestCase>& tests) {
    tests.push_back({"graph adds nodes and edges with properties", []() {
                         Graph graph;
                         Result<std::uint64_t> alice = graph.add_node("Person", person_props("Alice", 25));
                         Result<std::uint64_t> bob = graph.add_node("Person", person_props("Bob", 28));
                         Result<std::uint64_t> edge = graph.add_edge(alice.value(), bob.value(), "FOLLOWS", {});
                         bool ok = true;
                         ok &= expect(alice.is_ok() && bob.is_ok() && edge.is_ok(), "add operations should succeed");
                         ok &= expect(graph.node_count() == 2, "node count should be 2");
                         ok &= expect(graph.edge_count() == 1, "edge count should be 1");
                         ok &= expect(graph.get_node(alice.value()).value()->properties["name"].to_string() == "Alice",
                                      "node property should be readable");
                         return ok;
                     }});

    tests.push_back({"graph reports missing node and edge", []() {
                         Graph graph;
                         bool ok = true;
                         ok &= expect(graph.get_node(99).is_error(), "missing node should error");
                         ok &= expect(graph.get_edge(42).is_error(), "missing edge should error");
                         return ok;
                     }});

    tests.push_back({"graph label index lookup is exact", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("City", {{"name", PropertyValue::string_value("Kharagpur")}});
                         graph.add_node("Person", person_props("Bob", 28));
                         std::vector<std::uint64_t> people = graph.get_nodes_by_label("Person");
                         bool ok = true;
                         ok &= expect(people.size() == 2, "Person label should return two ids");
                         ok &= expect(people[0] == 1 && people[1] == 3, "label lookup should be sorted by id");
                         return ok;
                     }});

    tests.push_back({"graph adjacency and neighbors are maintained", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("Person", person_props("Bob", 28));
                         graph.add_node("Person", person_props("Charlie", 22));
                         graph.add_edge(1, 2, "FOLLOWS", {});
                         graph.add_edge(3, 1, "FOLLOWS", {});
                         bool ok = true;
                         ok &= expect(graph.get_out_edges(1).size() == 1, "Alice should have one outgoing edge");
                         ok &= expect(graph.get_in_edges(1).size() == 1, "Alice should have one incoming edge");
                         ok &= expect(graph.get_neighbors(1, Direction::OUT)[0] == 2, "out neighbor should be Bob");
                         ok &= expect(graph.get_neighbors(1, Direction::IN)[0] == 3, "in neighbor should be Charlie");
                         return ok;
                     }});

    tests.push_back({"graph remove_edge updates both adjacency lists", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("Person", person_props("Bob", 28));
                         graph.add_edge(1, 2, "FOLLOWS", {});
                         Result<void> removed = graph.remove_edge(1);
                         bool ok = true;
                         ok &= expect(removed.is_ok(), "remove_edge should succeed");
                         ok &= expect(graph.edge_count() == 0, "edge should be gone");
                         ok &= expect(graph.get_out_edges(1).empty(), "out adjacency should be empty");
                         ok &= expect(graph.get_in_edges(2).empty(), "in adjacency should be empty");
                         return ok;
                     }});

    tests.push_back({"graph remove_node cascades connected edges", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("Person", person_props("Bob", 28));
                         graph.add_node("Person", person_props("Charlie", 22));
                         graph.add_edge(1, 2, "FOLLOWS", {});
                         graph.add_edge(3, 1, "FOLLOWS", {});
                         Result<void> removed = graph.remove_node(1);
                         bool ok = true;
                         ok &= expect(removed.is_ok(), "remove_node should succeed");
                         ok &= expect(graph.node_count() == 2, "one node should be removed");
                         ok &= expect(graph.edge_count() == 0, "connected edges should be removed");
                         ok &= expect(graph.get_nodes_by_label("Person").size() == 2, "label index should shrink");
                         return ok;
                     }});

    tests.push_back({"graph clear resets counts and ids", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("Person", person_props("Bob", 28));
                         graph.add_edge(1, 2, "FOLLOWS", {});
                         graph.clear();
                         Result<std::uint64_t> node = graph.add_node("Person", person_props("New", 1));
                         bool ok = true;
                         ok &= expect(graph.node_count() == 1 && graph.edge_count() == 0, "clear should empty graph");
                         ok &= expect(node.value() == 1, "node ids should restart after clear");
                         return ok;
                     }});

    tests.push_back({"graph rejects invalid edge endpoints", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         Result<std::uint64_t> edge = graph.add_edge(1, 99, "FOLLOWS", {});
                         bool ok = true;
                         ok &= expect(edge.is_error(), "invalid target should error");
                         ok &= expect(graph.edge_count() == 0, "failed edge should not be inserted");
                         return ok;
                     }});

    tests.push_back({"graph allows parallel edges", []() {
                         Graph graph;
                         graph.add_node("Person", person_props("Alice", 25));
                         graph.add_node("Person", person_props("Bob", 28));
                         graph.add_edge(1, 2, "FOLLOWS", {});
                         graph.add_edge(1, 2, "FOLLOWS", {{"since", PropertyValue::int_value(2024)}});
                         bool ok = true;
                         ok &= expect(graph.edge_count() == 2, "parallel edges should both exist");
                         ok &= expect(graph.get_out_edges(1).size() == 2, "both edge ids should be in adjacency");
                         return ok;
                     }});

    tests.push_back({"property values compare numeric types safely", []() {
                         PropertyValue a = PropertyValue::int_value(4);
                         PropertyValue b = PropertyValue::double_value(4.0);
                         PropertyValue text = PropertyValue::string_value("x");
                         bool ok = true;
                         ok &= expect(a.equals(b).value(), "int and double equality should promote numerically");
                         ok &= expect(a.compare(PropertyValue::double_value(5.0)).value() < 0,
                                      "numeric ordering should work");
                         ok &= expect(text.compare(PropertyValue::bool_value(true)).is_error(),
                                      "invalid ordering should return an error");
                         return ok;
                     }});
}

} // namespace

