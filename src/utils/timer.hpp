#pragma once

#include <chrono>

namespace graphforge {

class Timer {
public:
    Timer() : start_(std::chrono::steady_clock::now()) {}

    double elapsed_ms() const {
        std::chrono::duration<double, std::milli> diff = std::chrono::steady_clock::now() - start_;
        return diff.count();
    }

private:
    std::chrono::steady_clock::time_point start_;
};

} // namespace graphforge

