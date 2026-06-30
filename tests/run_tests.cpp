#include <cmath>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::function<bool()> fn;
};

bool expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cout << "    " << message << "\n";
    }
    return condition;
}

bool contains_text(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

bool approx(double lhs, double rhs, double eps) {
    return std::fabs(lhs - rhs) <= eps;
}

#include "test_graph.cpp"
#include "test_lexer.cpp"
#include "test_parser.cpp"
#include "test_executor.cpp"
#include "test_storage.cpp"
#include "test_algorithms.cpp"

int main() {
    std::vector<TestCase> tests;
    register_graph_tests(tests);
    register_lexer_tests(tests);
    register_parser_tests(tests);
    register_executor_tests(tests);
    register_storage_tests(tests);
    register_algorithm_tests(tests);

    const char* term = std::getenv("TERM");
    bool color = term != 0 && std::string(term) != "dumb";
    int passed = 0;

    for (std::size_t i = 0; i < tests.size(); ++i) {
        bool ok = tests[i].fn();
        if (ok) {
            ++passed;
            std::cout << (color ? "\033[32mPASS\033[0m " : "PASS ") << tests[i].name << "\n";
        } else {
            std::cout << (color ? "\033[31mFAIL\033[0m " : "FAIL ") << tests[i].name << "\n";
        }
    }

    std::cout << passed << "/" << tests.size() << " tests passed\n";
    return passed == static_cast<int>(tests.size()) ? 0 : 1;
}

