#pragma once

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "core/property.hpp"

namespace graphforge {

class Serializer {
public:
    static bool write_uint32(std::ostream& out, std::uint32_t value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
        return out.good();
    }

    static bool read_uint32(std::istream& in, std::uint32_t& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        return in.good();
    }

    static bool write_uint64(std::ostream& out, std::uint64_t value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
        return out.good();
    }

    static bool read_uint64(std::istream& in, std::uint64_t& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        return in.good();
    }

    static bool write_int64(std::ostream& out, std::int64_t value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
        return out.good();
    }

    static bool read_int64(std::istream& in, std::int64_t& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        return in.good();
    }

    static bool write_double(std::ostream& out, double value) {
        out.write(reinterpret_cast<const char*>(&value), sizeof(value));
        return out.good();
    }

    static bool read_double(std::istream& in, double& value) {
        in.read(reinterpret_cast<char*>(&value), sizeof(value));
        return in.good();
    }

    static bool write_bool(std::ostream& out, bool value) {
        std::uint32_t encoded = value ? 1U : 0U;
        return write_uint32(out, encoded);
    }

    static bool read_bool(std::istream& in, bool& value) {
        std::uint32_t encoded = 0;
        if (!read_uint32(in, encoded)) {
            return false;
        }
        value = encoded != 0;
        return true;
    }

    static bool write_string(std::ostream& out, const std::string& value) {
        if (!write_uint64(out, static_cast<std::uint64_t>(value.size()))) {
            return false;
        }
        out.write(value.data(), static_cast<std::streamsize>(value.size()));
        return out.good();
    }

    static bool read_string(std::istream& in, std::string& value) {
        std::uint64_t length = 0;
        if (!read_uint64(in, length)) {
            return false;
        }
        if (length > 16ULL * 1024ULL * 1024ULL) {
            return false;
        }
        value.assign(static_cast<std::size_t>(length), '\0');
        if (length > 0) {
            in.read(&value[0], static_cast<std::streamsize>(length));
        }
        return in.good();
    }

    static bool write_property(std::ostream& out, const PropertyValue& value) {
        if (!write_uint32(out, static_cast<std::uint32_t>(value.type()))) {
            return false;
        }
        switch (value.type()) {
            case PropertyType::STRING:
                return write_string(out, value.as_string());
            case PropertyType::INTEGER:
                return write_int64(out, value.as_int());
            case PropertyType::DOUBLE:
                return write_double(out, value.as_double());
            case PropertyType::BOOLEAN:
                return write_bool(out, value.as_bool());
        }
        return false;
    }

    static bool read_property(std::istream& in, PropertyValue& value) {
        std::uint32_t type_tag = 0;
        if (!read_uint32(in, type_tag)) {
            return false;
        }
        PropertyType type = static_cast<PropertyType>(type_tag);
        switch (type) {
            case PropertyType::STRING: {
                std::string text;
                if (!read_string(in, text)) {
                    return false;
                }
                value = PropertyValue::string_value(text);
                return true;
            }
            case PropertyType::INTEGER: {
                std::int64_t number = 0;
                if (!read_int64(in, number)) {
                    return false;
                }
                value = PropertyValue::int_value(number);
                return true;
            }
            case PropertyType::DOUBLE: {
                double number = 0.0;
                if (!read_double(in, number)) {
                    return false;
                }
                value = PropertyValue::double_value(number);
                return true;
            }
            case PropertyType::BOOLEAN: {
                bool flag = false;
                if (!read_bool(in, flag)) {
                    return false;
                }
                value = PropertyValue::bool_value(flag);
                return true;
            }
        }
        return false;
    }
};

} // namespace graphforge

