#include "query/lexer.hpp"

namespace {

using namespace graphforge;

Result<std::vector<Token>> lex(const std::string& query) {
    Lexer lexer(query);
    return lexer.scan_tokens();
}

void register_lexer_tests(std::vector<TestCase>& tests) {
    tests.push_back({"lexer tokenizes every keyword", []() {
                         std::string query =
                             "CREATE MATCH RETURN WHERE DELETE SET SHOW SAVE LOAD CLEAR HELP EXIT QUIT BFS DFS "
                             "SHORTEST_PATH PAGERANK FROM TO MAX_DEPTH ITERATIONS DAMPING WEIGHT NODES EDGES "
                             "STATS AND OR NOT TRUE FALSE";
                         Result<std::vector<Token>> tokens = lex(query);
                         bool ok = expect(tokens.is_ok(), "keywords should lex");
                         ok &= expect(tokens.value().size() == 32, "31 keywords plus EOF expected");
                         ok &= expect(tokens.value()[0].type == TokenType::CREATE, "first token should be CREATE");
                         ok &= expect(tokens.value()[30].type == TokenType::FALSE, "last keyword should be FALSE");
                         return ok;
                     }});

    tests.push_back({"lexer keeps identifiers distinct from keywords", []() {
                         Result<std::vector<Token>> tokens = lex("matchbox MATCH n Person");
                         bool ok = true;
                         ok &= expect(tokens.is_ok(), "identifier query should lex");
                         ok &= expect(tokens.value()[0].type == TokenType::IDENTIFIER, "matchbox is identifier");
                         ok &= expect(tokens.value()[1].type == TokenType::MATCH, "MATCH is keyword");
                         ok &= expect(tokens.value()[2].lexeme == "n", "variable should remain lowercase");
                         return ok;
                     }});

    tests.push_back({"lexer scans string integer double and bool literals", []() {
                         Result<std::vector<Token>> tokens = lex("\"Alice\" 25 8.8 true false");
                         bool ok = true;
                         ok &= expect(tokens.is_ok(), "literals should lex");
                         ok &= expect(tokens.value()[0].literal.to_string() == "Alice", "string literal");
                         ok &= expect(tokens.value()[1].literal.as_int() == 25, "integer literal");
                         ok &= expect(approx(tokens.value()[2].literal.as_double(), 8.8, 1e-9), "double literal");
                         ok &= expect(tokens.value()[3].literal.as_bool(), "true literal");
                         ok &= expect(!tokens.value()[4].literal.as_bool(), "false literal");
                         return ok;
                     }});

    tests.push_back({"lexer scans symbols and compound operators", []() {
                         Result<std::vector<Token>> tokens = lex("()[]{}:,. -> >= <= != - > < = ! + *");
                         bool ok = true;
                         ok &= expect(tokens.is_ok(), "symbols should lex");
                         ok &= expect(tokens.value()[0].type == TokenType::LEFT_PAREN, "left paren");
                         ok &= expect(tokens.value()[9].type == TokenType::ARROW, "arrow token");
                         ok &= expect(tokens.value()[10].type == TokenType::GREATER_EQUAL, "greater equal");
                         ok &= expect(tokens.value()[11].type == TokenType::LESS_EQUAL, "less equal");
                         ok &= expect(tokens.value()[12].type == TokenType::BANG_EQUAL, "bang equal");
                         return ok;
                     }});

    tests.push_back({"lexer skips comments and whitespace", []() {
                         Result<std::vector<Token>> tokens = lex("  -- hello\nCREATE   (n)");
                         bool ok = true;
                         ok &= expect(tokens.is_ok(), "comment input should lex");
                         ok &= expect(tokens.value()[0].type == TokenType::CREATE, "comment should be skipped");
                         ok &= expect(tokens.value()[1].type == TokenType::LEFT_PAREN, "whitespace should be skipped");
                         return ok;
                     }});

    tests.push_back({"lexer accepts empty input", []() {
                         Result<std::vector<Token>> tokens = lex("   \n\t");
                         bool ok = true;
                         ok &= expect(tokens.is_ok(), "empty input should lex");
                         ok &= expect(tokens.value().size() == 1, "only EOF token expected");
                         return ok;
                     }});

    tests.push_back({"lexer reports unterminated string", []() {
                         Result<std::vector<Token>> tokens = lex("\"Alice");
                         return expect(tokens.is_error() && contains_text(tokens.error(), "unterminated"),
                                       "unterminated string should error");
                     }});

    tests.push_back({"lexer reports invalid characters", []() {
                         Result<std::vector<Token>> tokens = lex("@");
                         return expect(tokens.is_error() && contains_text(tokens.error(), "invalid character"),
                                       "invalid character should error");
                     }});
}

} // namespace
