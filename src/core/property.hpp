#pragma once

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

#include "utils/result.hpp"

namespace graphforge {

enum class PropertyType {
    STRING = 1,
    INTEGER = 2,
    DOUBLE = 3,
    BOOLEAN = 4
};

class PropertyValue {
public:
    PropertyValue()
        : type_(PropertyType::STRING), s_val_(""), i_val_(0), d_val_(0.0), b_val_(false) {}

    static PropertyValue string_value(const std::string& value) {
        PropertyValue prop;
        prop.type_ = PropertyType::STRING;
        prop.s_val_ = value;
        return prop;
    }

    static PropertyValue int_value(std::int64_t value) {
        PropertyValue prop;
        prop.type_ = PropertyType::INTEGER;
        prop.i_val_ = value;
        return prop;
    }

    static PropertyValue double_value(double value) {
        PropertyValue prop;
        prop.type_ = PropertyType::DOUBLE;
        prop.d_val_ = value;
        return prop;
    }

    static PropertyValue bool_value(bool value) {
        PropertyValue prop;
        prop.type_ = PropertyType::BOOLEAN;
        prop.b_val_ = value;
        return prop;
    }

    PropertyType type() const {
        return type_;
    }

    const std::string& as_string() const {
        return s_val_;
    }

    std::int64_t as_int() const {
        return i_val_;
    }

    double as_double() const {
        return d_val_;
    }

    bool as_bool() const {
        return b_val_;
    }

    bool is_numeric() const {
        return type_ == PropertyType::INTEGER || type_ == PropertyType::DOUBLE;
    }

    double numeric_value() const {
        return type_ == PropertyType::INTEGER ? static_cast<double>(i_val_) : d_val_;
    }

    std::string to_string() const {
        switch (type_) {
            case PropertyType::STRING:
                return s_val_;
            case PropertyType::INTEGER:
                return std::to_string(i_val_);
            case PropertyType::DOUBLE:
                return format_double(d_val_);
            case PropertyType::BOOLEAN:
                return b_val_ ? "true" : "false";
        }
        return "";
    }

    std::string to_literal() const {
        if (type_ == PropertyType::STRING) {
            return "\"" + s_val_ + "\"";
        }
        return to_string();
    }

    Result<bool> equals(const PropertyValue& other) const {
        if (is_numeric() && other.is_numeric()) {
            return Result<bool>::ok(std::fabs(numeric_value() - other.numeric_value()) < 1e-9);
        }
        if (type_ != other.type_) {
            return Result<bool>::ok(false);
        }
        switch (type_) {
            case PropertyType::STRING:
                return Result<bool>::ok(s_val_ == other.s_val_);
            case PropertyType::INTEGER:
                return Result<bool>::ok(i_val_ == other.i_val_);
            case PropertyType::DOUBLE:
                return Result<bool>::ok(std::fabs(d_val_ - other.d_val_) < 1e-9);
            case PropertyType::BOOLEAN:
                return Result<bool>::ok(b_val_ == other.b_val_);
        }
        return Result<bool>::ok(false);
    }

    Result<int> compare(const PropertyValue& other) const {
        if (is_numeric() && other.is_numeric()) {
            double lhs = numeric_value();
            double rhs = other.numeric_value();
            if (std::fabs(lhs - rhs) < 1e-9) {
                return Result<int>::ok(0);
            }
            return Result<int>::ok(lhs < rhs ? -1 : 1);
        }
        if (type_ == PropertyType::STRING && other.type_ == PropertyType::STRING) {
            if (s_val_ == other.s_val_) {
                return Result<int>::ok(0);
            }
            return Result<int>::ok(s_val_ < other.s_val_ ? -1 : 1);
        }
        return Result<int>::error("invalid comparison between " + type_name(type_) +
                                  " and " + type_name(other.type_));
    }

    static std::string type_name(PropertyType type) {
        switch (type) {
            case PropertyType::STRING:
                return "string";
            case PropertyType::INTEGER:
                return "integer";
            case PropertyType::DOUBLE:
                return "double";
            case PropertyType::BOOLEAN:
                return "boolean";
        }
        return "unknown";
    }

private:
    static std::string format_double(double value) {
        std::ostringstream out;
        out << std::setprecision(12) << value;
        std::string text = out.str();
        std::size_t dot = text.find('.');
        if (dot != std::string::npos) {
            while (!text.empty() && text[text.size() - 1] == '0') {
                text.erase(text.size() - 1);
            }
            if (!text.empty() && text[text.size() - 1] == '.') {
                text.erase(text.size() - 1);
            }
        }
        return text;
    }

    PropertyType type_;
    std::string s_val_;
    std::int64_t i_val_;
    double d_val_;
    bool b_val_;
};

} // namespace graphforge

