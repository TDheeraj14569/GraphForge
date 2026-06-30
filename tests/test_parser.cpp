#include "query/lexer.hpp"
#include "query/parser.hpp"

namespace {

using namespace graphforge;

Result<Statement> parse_query(const std::string& query) {
    Lexer lexer(query);
    Result<std::vector<Token>> tokens = lexer.scan_tokens();
    if (tokens.is_error()) {
        return Result<Statement>::error(tokens.error());
    }
    Parser parser(tokens.value());
    return parser.parse();
}

void register_parser_tests(std::vector<TestCase>& tests) {
    tests.push_back({"parser handles CREATE node", []() {
                         Result<Statement> stmt = parse_query("CREATE (n:Person {name: \"Alice\", age: 25})");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "CREATE should parse");
                         ok &= expect(stmt.value().type == StatementType::CREATE_NODE, "statement type");
                         ok &= expect(stmt.value().create_node.label == "Person", "node label");
                         ok &= expect(stmt.value().create_node.properties.size() == 2, "properties");
                         return ok;
                     }});

    tests.push_back({"parser handles MATCH CREATE edge", []() {
                         Result<Statement> stmt = parse_query(
                             "MATCH (a:Person {name: \"Alice\"}), (b:Person {name: \"Bob\"}) "
                             "CREATE (a)-[:FOLLOWS {since: 2021}]->(b)");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "MATCH CREATE should parse");
                         ok &= expect(stmt.value().type == StatementType::MATCH_CREATE_EDGE, "statement type");
                         ok &= expect(stmt.value().match.nodes.size() == 2, "two node patterns");
                         ok &= expect(stmt.value().create_edge.type == "FOLLOWS", "edge type");
                         return ok;
                     }});

    tests.push_back({"parser handles MATCH node RETURN", []() {
                         Result<Statement> stmt = parse_query("MATCH (n:Person) RETURN n");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "MATCH RETURN should parse");
                         ok &= expect(stmt.value().type == StatementType::MATCH_RETURN, "statement type");
                         ok &= expect(stmt.value().return_items.size() == 1, "one return item");
                         ok &= expect(!stmt.value().return_items[0].has_property, "return variable");
                         return ok;
                     }});

    tests.push_back({"parser handles MATCH WHERE RETURN", []() {
                         Result<Statement> stmt = parse_query("MATCH (n:Person) WHERE n.age > 20 RETURN n.name, n.age");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "WHERE query should parse");
                         ok &= expect(stmt.value().where.get() != 0, "where expression exists");
                         ok &= expect(stmt.value().return_items.size() == 2, "two return items");
                         return ok;
                     }});

    tests.push_back({"parser handles relationship RETURN", []() {
                         Result<Statement> stmt =
                             parse_query("MATCH (a:Person)-[:FOLLOWS]->(b:Person) RETURN a.name, b.name");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "relationship query should parse");
                         ok &= expect(stmt.value().match.has_relationship, "relationship pattern");
                         ok &= expect(stmt.value().match.edge.type == "FOLLOWS", "edge type");
                         return ok;
                     }});

    tests.push_back({"parser handles relationship WHERE RETURN", []() {
                         Result<Statement> stmt = parse_query(
                             "MATCH (a:Person)-[:FOLLOWS]->(b:Person) WHERE a.name = \"Alice\" RETURN b.name");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "relationship WHERE should parse");
                         ok &= expect(stmt.value().where.get() != 0, "where expression exists");
                         ok &= expect(stmt.value().return_items[0].variable == "b", "return b.name");
                         return ok;
                     }});

    tests.push_back({"parser handles SET and DELETE", []() {
                         Result<Statement> set_stmt =
                             parse_query("MATCH (n:Person {name: \"Alice\"}) SET n.city = \"Kharagpur\"");
                         Result<Statement> delete_stmt =
                             parse_query("MATCH (n:Person {name: \"Alice\"}) DELETE n");
                         bool ok = true;
                         ok &= expect(set_stmt.is_ok() && set_stmt.value().type == StatementType::MATCH_SET,
                                      "SET should parse");
                         ok &= expect(delete_stmt.is_ok() && delete_stmt.value().type == StatementType::MATCH_DELETE,
                                      "DELETE should parse");
                         return ok;
                     }});

    tests.push_back({"parser handles DELETE edge variable", []() {
                         Result<Statement> stmt =
                             parse_query("MATCH (a)-[r:FOLLOWS]->(b) WHERE a.name = \"Alice\" DELETE r");
                         bool ok = true;
                         ok &= expect(stmt.is_ok(), "DELETE edge should parse");
                         ok &= expect(stmt.value().match.edge.variable == "r", "edge variable should bind");
                         ok &= expect(stmt.value().target_variable == "r", "delete target");
                         return ok;
                     }});

    tests.push_back({"parser handles algorithm statements", []() {
                         bool ok = true;
                         ok &= expect(parse_query("BFS FROM (n:Person {name: \"Alice\"}) MAX_DEPTH 3").is_ok(),
                                      "BFS should parse");
                         ok &= expect(parse_query("DFS FROM (n:Person {name: \"Alice\"}) MAX_DEPTH 5").is_ok(),
                                      "DFS should parse");
                         ok &= expect(parse_query(
                                          "SHORTEST_PATH FROM (a:City {name: \"A\"}) TO (b:City {name: \"B\"}) "
                                          "WEIGHT distance")
                                          .is_ok(),
                                      "shortest path should parse");
                         ok &= expect(parse_query("PAGERANK ITERATIONS 20 DAMPING 0.85").is_ok(),
                                      "pagerank should parse");
                         return ok;
                     }});

    tests.push_back({"parser reports malformed query", []() {
                         Result<Statement> stmt = parse_query("CREATE (n:Person {name: \"Alice\"}");
                         return expect(stmt.is_error() && contains_text(stmt.error(), "expected"),
                                       "malformed query should produce parse error");
                     }});
}

} // namespace

