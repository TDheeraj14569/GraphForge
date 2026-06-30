#include "query/executor.hpp"

namespace {

using namespace graphforge;

Result<QueryResult> run_query(Executor& executor, const std::string& query) {
    return executor.execute(query);
}

void build_people_graph(Executor& executor) {
    run_query(executor, "CREATE (alice:Person {name: \"Alice\", age: 25, city: \"Kharagpur\"})");
    run_query(executor, "CREATE (bob:Person {name: \"Bob\", age: 28, city: \"Mumbai\"})");
    run_query(executor, "CREATE (charlie:Person {name: \"Charlie\", age: 22, city: \"Delhi\"})");
    run_query(executor, "CREATE (diana:Person {name: \"Diana\", age: 27, city: \"Kharagpur\"})");
    run_query(executor, "CREATE (eve:Person {name: \"Eve\", age: 24, city: \"Bangalore\"})");
    run_query(executor,
              "MATCH (a:Person {name: \"Alice\"}), (b:Person {name: \"Bob\"}) "
              "CREATE (a)-[:FOLLOWS {since: 2021}]->(b)");
    run_query(executor,
              "MATCH (a:Person {name: \"Alice\"}), (c:Person {name: \"Charlie\"}) "
              "CREATE (a)-[:FOLLOWS]->(c)");
    run_query(executor,
              "MATCH (b:Person {name: \"Bob\"}), (c:Person {name: \"Charlie\"}) "
              "CREATE (b)-[:FOLLOWS]->(c)");
    run_query(executor,
              "MATCH (c:Person {name: \"Charlie\"}), (d:Person {name: \"Diana\"}) "
              "CREATE (c)-[:FOLLOWS]->(d)");
    run_query(executor,
              "MATCH (d:Person {name: \"Diana\"}), (a:Person {name: \"Alice\"}) "
              "CREATE (d)-[:FOLLOWS]->(a)");
}

void register_executor_tests(std::vector<TestCase>& tests) {
    tests.push_back({"executor CREATE adds nodes", []() {
                         Executor executor;
                         Result<QueryResult> result =
                             run_query(executor, "CREATE (n:Person {name: \"Alice\", age: 25})");
                         bool ok = true;
                         ok &= expect(result.is_ok(), "CREATE should execute");
                         ok &= expect(executor.graph().node_count() == 1, "one node should be present");
                         return ok;
                     }});

    tests.push_back({"executor MATCH returns expected rows", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> result =
                             run_query(executor, "MATCH (n:Person) RETURN n.name, n.age");
                         bool ok = true;
                         ok &= expect(result.is_ok(), "MATCH RETURN should execute");
                         ok &= expect(contains_text(result.value().text, "Alice"), "Alice should appear");
                         ok &= expect(contains_text(result.value().text, "Charlie"), "Charlie should appear");
                         ok &= expect(contains_text(result.value().text, "5 rows"), "five rows expected");
                         return ok;
                     }});

    tests.push_back({"executor WHERE filters comparison operators", []() {
                         Executor executor;
                         build_people_graph(executor);
                         bool ok = true;
                         Result<QueryResult> gt =
                             run_query(executor, "MATCH (n:Person) WHERE n.age > 24 RETURN n.name");
                         Result<QueryResult> ne =
                             run_query(executor, "MATCH (n:Person) WHERE n.age != 25 RETURN n.name");
                         Result<QueryResult> le =
                             run_query(executor, "MATCH (n:Person) WHERE n.age <= 24 RETURN n.name");
                         ok &= expect(gt.is_ok() && contains_text(gt.value().text, "3 rows"), "> filter");
                         ok &= expect(ne.is_ok() && contains_text(ne.value().text, "4 rows"), "!= filter");
                         ok &= expect(le.is_ok() && contains_text(le.value().text, "2 rows"), "<= filter");
                         return ok;
                     }});

    tests.push_back({"executor relationship pattern works end to end", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> result =
                             run_query(executor,
                                       "MATCH (a:Person)-[:FOLLOWS]->(b:Person) "
                                       "WHERE a.name = \"Alice\" RETURN b.name");
                         bool ok = true;
                         ok &= expect(result.is_ok(), "relationship query should execute");
                         ok &= expect(contains_text(result.value().text, "Bob"), "Bob should be followed");
                         ok &= expect(contains_text(result.value().text, "Charlie"), "Charlie should be followed");
                         ok &= expect(contains_text(result.value().text, "2 rows"), "two rows expected");
                         return ok;
                     }});

    tests.push_back({"executor SET updates the right node", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> set_result =
                             run_query(executor, "MATCH (n:Person {name: \"Alice\"}) SET n.age = 26");
                         Result<QueryResult> match_result =
                             run_query(executor, "MATCH (n:Person {name: \"Alice\"}) RETURN n.age");
                         bool ok = true;
                         ok &= expect(set_result.is_ok(), "SET should execute");
                         ok &= expect(match_result.is_ok() && contains_text(match_result.value().text, "26"),
                                      "Alice age should be updated");
                         return ok;
                     }});

    tests.push_back({"executor DELETE edge removes only that edge", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> del =
                             run_query(executor,
                                       "MATCH (a)-[r:FOLLOWS]->(b) WHERE a.name = \"Alice\" DELETE r");
                         bool ok = true;
                         ok &= expect(del.is_ok(), "DELETE edge should execute");
                         ok &= expect(executor.graph().edge_count() == 3, "two Alice edges should be removed");
                         ok &= expect(executor.graph().node_count() == 5, "nodes should remain");
                         return ok;
                     }});

    tests.push_back({"executor DELETE node cascades edges", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> del =
                             run_query(executor, "MATCH (n:Person {name: \"Charlie\"}) DELETE n");
                         bool ok = true;
                         ok &= expect(del.is_ok(), "DELETE node should execute");
                         ok &= expect(executor.graph().node_count() == 4, "one node should be deleted");
                         ok &= expect(executor.graph().edge_count() == 2, "incident edges should be deleted");
                         return ok;
                     }});

    tests.push_back({"executor SHOW STATS reports counts", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> result = run_query(executor, "SHOW STATS");
                         bool ok = true;
                         ok &= expect(result.is_ok(), "SHOW STATS should execute");
                         ok &= expect(contains_text(result.value().text, "label:Person"), "label count");
                         ok &= expect(contains_text(result.value().text, "edge:FOLLOWS"), "edge type count");
                         return ok;
                     }});

    tests.push_back({"executor reports missing WHERE property", []() {
                         Executor executor;
                         build_people_graph(executor);
                         Result<QueryResult> result =
                             run_query(executor, "MATCH (n:Person) WHERE n.missing = 1 RETURN n.name");
                         return expect(result.is_error() && contains_text(result.error(), "no such property"),
                                       "missing property should be a clear error");
                     }});
}

} // namespace

