#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "query/executor.hpp"
#include "utils/timer.hpp"

namespace {

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool starts_with_comment(const std::string& line) {
    std::string t = trim(line);
    return t.size() >= 2 && t[0] == '-' && t[1] == '-';
}

bool statement_complete(const std::string& text) {
    int paren = 0;
    int bracket = 0;
    int brace = 0;
    bool in_string = false;
    bool escaped = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (in_string) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                in_string = false;
            }
            continue;
        }
        if (c == '"') {
            in_string = true;
        } else if (c == '(') {
            ++paren;
        } else if (c == ')') {
            --paren;
        } else if (c == '[') {
            ++bracket;
        } else if (c == ']') {
            --bracket;
        } else if (c == '{') {
            ++brace;
        } else if (c == '}') {
            --brace;
        }
    }
    return !in_string && paren <= 0 && bracket <= 0 && brace <= 0;
}

bool execute_and_print(graphforge::Executor& executor,
                       const std::string& statement,
                       bool show_query,
                       bool show_time) {
    std::string query = trim(statement);
    if (query.empty() || starts_with_comment(query)) {
        return false;
    }
    if (show_query) {
        std::cout << "graphforge> " << query << "\n";
    }
    graphforge::Timer timer;
    graphforge::Result<graphforge::QueryResult> result = executor.execute(query);
    double elapsed = timer.elapsed_ms();
    if (result.is_error()) {
        std::cout << "error: " << result.error() << "\n";
    } else {
        if (!result.value().text.empty()) {
            std::cout << result.value().text << "\n";
        }
        if (show_time) {
            std::cout << "time: " << elapsed << " ms\n";
        }
        if (result.value().should_exit) {
            return true;
        }
    }
    if (show_query || show_time) {
        std::cout << "\n";
    }
    return false;
}

int run_batch(const std::string& filename) {
    std::ifstream in(filename.c_str());
    if (!in) {
        std::cerr << "could not open batch file: " << filename << "\n";
        return 1;
    }

    graphforge::Executor executor;
    std::string line;
    std::string statement;
    while (std::getline(in, line)) {
        if (trim(line).empty() || starts_with_comment(line)) {
            continue;
        }
        if (!statement.empty()) {
            statement += "\n";
        }
        statement += line;
        if (statement_complete(statement)) {
            bool should_exit = execute_and_print(executor, statement, true, false);
            statement.clear();
            if (should_exit) {
                break;
            }
        }
    }
    if (!trim(statement).empty()) {
        execute_and_print(executor, statement, true, false);
    }
    return 0;
}

int run_repl() {
    graphforge::Executor executor;
    std::cout << "GraphForge 0.1\n";
    std::cout << "Type HELP for commands, EXIT to quit.\n";
    std::string line;
    std::string statement;
    while (true) {
        std::cout << (statement.empty() ? "graphforge> " : "..........> ");
        if (!std::getline(std::cin, line)) {
            std::cout << "\n";
            break;
        }
        if (trim(line).empty() && statement.empty()) {
            continue;
        }
        if (!statement.empty()) {
            statement += "\n";
        }
        statement += line;
        if (!statement_complete(statement)) {
            continue;
        }
        bool should_exit = execute_and_print(executor, statement, false, true);
        statement.clear();
        if (should_exit) {
            break;
        }
    }
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        return run_batch(argv[1]);
    }
    return run_repl();
}

