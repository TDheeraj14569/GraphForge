#include <numeric>

#include "algo/pathfinding.hpp"
#include "algo/ranking.hpp"
#include "algo/traversal.hpp"

namespace {

using namespace graphforge;

Graph algorithm_graph() {
    Graph graph;
    graph.add_node("Node", {{"name", PropertyValue::string_value("A")}});
    graph.add_node("Node", {{"name", PropertyValue::string_value("B")}});
    graph.add_node("Node", {{"name", PropertyValue::string_value("C")}});
    graph.add_node("Node", {{"name", PropertyValue::string_value("D")}});
    graph.add_node("Node", {{"name", PropertyValue::string_value("E")}});
    graph.add_node("Node", {{"name", PropertyValue::string_value("F")}});
    graph.add_edge(1, 2, "LINK", {{"weight", PropertyValue::int_value(1)}});
    graph.add_edge(2, 3, "LINK", {{"weight", PropertyValue::int_value(3)}});
    graph.add_edge(3, 4, "LINK", {{"weight", PropertyValue::int_value(1)}});
    graph.add_edge(1, 5, "LINK", {{"weight", PropertyValue::int_value(2)}});
    graph.add_edge(5, 4, "LINK", {{"weight", PropertyValue::int_value(2)}});
    graph.add_edge(2, 5, "LINK", {{"weight", PropertyValue::int_value(1)}});
    return graph;
}

std::vector<std::uint64_t> bfs_ids(const std::vector<BfsEntry>& entries) {
    std::vector<std::uint64_t> ids;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        ids.push_back(entries[i].node_id);
    }
    return ids;
}

std::vector<std::uint64_t> dfs_ids(const std::vector<DfsEntry>& entries) {
    std::vector<std::uint64_t> ids;
    for (std::size_t i = 0; i < entries.size(); ++i) {
        ids.push_back(entries[i].node_id);
    }
    return ids;
}

void register_algorithm_tests(std::vector<TestCase>& tests) {
    tests.push_back({"algorithms BFS is deterministic level order", []() {
                         Graph graph = algorithm_graph();
                         std::vector<BfsEntry> entries = breadth_first_search(graph, 1, -1);
                         std::vector<std::uint64_t> expected = {1, 2, 5, 3, 4};
                         return expect(bfs_ids(entries) == expected, "BFS should be A, B, E, C, D");
                     }});

    tests.push_back({"algorithms BFS respects max depth", []() {
                         Graph graph = algorithm_graph();
                         std::vector<BfsEntry> entries = breadth_first_search(graph, 1, 1);
                         std::vector<std::uint64_t> expected = {1, 2, 5};
                         bool ok = true;
                         ok &= expect(bfs_ids(entries) == expected, "depth 1 BFS should be A, B, E");
                         ok &= expect(entries[2].depth == 1, "E should be at depth 1");
                         return ok;
                     }});

    tests.push_back({"algorithms DFS recursive order is documented", []() {
                         Graph graph = algorithm_graph();
                         std::vector<DfsEntry> entries = depth_first_search_recursive(graph, 1, -1);
                         std::vector<std::uint64_t> expected = {1, 2, 3, 4, 5};
                         bool ok = true;
                         ok &= expect(dfs_ids(entries) == expected,
                                      "recursive DFS follows sorted edge ids: A, B, C, D, E");
                         ok &= expect(entries[0].discovery_time == 1, "A discovery time");
                         ok &= expect(entries[0].finish_time == 10, "A finishes last");
                         return ok;
                     }});

    tests.push_back({"algorithms DFS iterative matches discovery order", []() {
                         Graph graph = algorithm_graph();
                         std::vector<std::uint64_t> order = depth_first_search_iterative(graph, 1, -1);
                         std::vector<std::uint64_t> expected = {1, 2, 3, 4, 5};
                         return expect(order == expected, "iterative DFS should match recursive discovery order");
                     }});

    tests.push_back({"algorithms Dijkstra picks tied lexicographic path", []() {
                         Graph graph = algorithm_graph();
                         Result<ShortestPathResult> result = dijkstra_shortest_path(graph, 1, 4, "weight");
                         std::vector<std::uint64_t> expected = {1, 2, 5, 4};
                         bool ok = true;
                         ok &= expect(result.is_ok(), "Dijkstra should find a path");
                         ok &= expect(result.value().path == expected, "tie should pick A-B-E-D over A-E-D");
                         ok &= expect(approx(result.value().distance, 4.0, 1e-9), "distance should be 4");
                         return ok;
                     }});

    tests.push_back({"algorithms Dijkstra reports unreachable target", []() {
                         Graph graph = algorithm_graph();
                         Result<ShortestPathResult> result = dijkstra_shortest_path(graph, 6, 1, "weight");
                         return expect(result.is_error() && contains_text(result.error(), "no path"),
                                       "unreachable path should error");
                     }});

    tests.push_back({"algorithms Dijkstra rejects negative weights", []() {
                         Graph graph;
                         graph.add_node("Node", {});
                         graph.add_node("Node", {});
                         graph.add_edge(1, 2, "LINK", {{"weight", PropertyValue::int_value(-1)}});
                         Result<ShortestPathResult> result = dijkstra_shortest_path(graph, 1, 2, "weight");
                         return expect(result.is_error() && contains_text(result.error(), "negative"),
                                       "negative weight should error");
                     }});

    tests.push_back({"algorithms Dijkstra uses default unit weight", []() {
                         Graph graph;
                         graph.add_node("Node", {});
                         graph.add_node("Node", {});
                         graph.add_edge(1, 2, "LINK", {});
                         Result<ShortestPathResult> result = dijkstra_shortest_path(graph, 1, 2, "weight");
                         bool ok = true;
                         ok &= expect(result.is_ok(), "missing weight should default to one");
                         ok &= expect(approx(result.value().distance, 1.0, 1e-9), "distance should be one");
                         return ok;
                     }});

    tests.push_back({"algorithms handle isolated node traversals", []() {
                         Graph graph;
                         graph.add_node("Node", {{"name", PropertyValue::string_value("Solo")}});
                         std::vector<BfsEntry> bfs = breadth_first_search(graph, 1, -1);
                         std::vector<DfsEntry> dfs = depth_first_search_recursive(graph, 1, -1);
                         bool ok = true;
                         ok &= expect(bfs.size() == 1 && bfs[0].node_id == 1, "BFS isolated node");
                         ok &= expect(dfs.size() == 1 && dfs[0].node_id == 1, "DFS isolated node");
                         return ok;
                     }});

    tests.push_back({"algorithms PageRank ranks D highest", []() {
                         Graph graph = algorithm_graph();
                         std::vector<PageRankEntry> ranks = pagerank(graph, 30, 0.85);
                         return expect(!ranks.empty() && ranks[0].node_id == 4, "D should have highest rank");
                     }});

    tests.push_back({"algorithms PageRank preserves rank mass with dangling nodes", []() {
                         Graph graph = algorithm_graph();
                         std::vector<PageRankEntry> ranks = pagerank(graph, 20, 0.85);
                         double sum = 0.0;
                         for (std::size_t i = 0; i < ranks.size(); ++i) {
                             sum += ranks[i].score;
                         }
                         return expect(approx(sum, 1.0, 1e-6), "PageRank scores should sum to 1");
                     }});
}

} // namespace

