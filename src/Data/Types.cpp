#include "Data/Types.hpp"

#include <stdexcept>

std::string column_type_to_string(const ColumnType type) {
    switch (type) {
        case ColumnType::Null: return "null";
        case ColumnType::Bool: return "bool";
        case ColumnType::Int64: return "int64";
        case ColumnType::Double: return "double";
        case ColumnType::String: return "string";
    }
    throw std::runtime_error("Error: Unknown column type");
}

ColumnType column_type_from_string(const std::string& type) {
    if (type == "null") return ColumnType::Null;
    if (type == "bool") return ColumnType::Bool;
    if (type == "int64") return ColumnType::Int64;
    if (type == "double") return ColumnType::Double;
    if (type == "string") return ColumnType::String;
    throw std::runtime_error("Error: Invalid column type in schema");
}

ColumnType detect_type(const nlohmann::json& value) {
    if (value.is_null()) return ColumnType::Null;
    if (value.is_boolean()) return ColumnType::Bool;
    if (value.is_number_integer() || value.is_number_unsigned()) return ColumnType::Int64;
    if (value.is_number_float()) return ColumnType::Double;
    return ColumnType::String;
}

nlohmann::json normalize_value(const nlohmann::json& value) {
    // we keep only basic scalar types directly.
    if (value.is_null() || value.is_boolean() || value.is_number() || value.is_string()) {
        return value;
    }
    // we store complex values as json string payload.
    return value.dump();
}
