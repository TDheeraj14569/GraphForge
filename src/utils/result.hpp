#pragma once

#include <string>

namespace graphforge {

template <typename T>
class Result {
public:
    Result() : ok_(false), value_(), error_("uninitialized result") {}

    static Result<T> ok(const T& value) {
        Result<T> result;
        result.ok_ = true;
        result.value_ = value;
        result.error_.clear();
        return result;
    }

    static Result<T> ok(T&& value) {
        Result<T> result;
        result.ok_ = true;
        result.value_ = static_cast<T&&>(value);
        result.error_.clear();
        return result;
    }

    static Result<T> error(const std::string& message) {
        Result<T> result;
        result.ok_ = false;
        result.error_ = message;
        return result;
    }

    bool is_ok() const {
        return ok_;
    }

    bool is_error() const {
        return !ok_;
    }

    const T& value() const {
        return value_;
    }

    T& value() {
        return value_;
    }

    const std::string& error() const {
        return error_;
    }

private:
    bool ok_;
    T value_;
    std::string error_;
};

template <>
class Result<void> {
public:
    Result() : ok_(false), error_("uninitialized result") {}

    static Result<void> ok() {
        Result<void> result;
        result.ok_ = true;
        result.error_.clear();
        return result;
    }

    static Result<void> error(const std::string& message) {
        Result<void> result;
        result.ok_ = false;
        result.error_ = message;
        return result;
    }

    bool is_ok() const {
        return ok_;
    }

    bool is_error() const {
        return !ok_;
    }

    const std::string& error() const {
        return error_;
    }

private:
    bool ok_;
    std::string error_;
};

} // namespace graphforge

