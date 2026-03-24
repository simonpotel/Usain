#pragma once

#include <string>

#include <nlohmann/json.hpp>

enum class ColumnType {
    Null,
    Bool,
    Int64,
    Double,
    String
};

// this function converts a column type to a string.
std::string column_type_to_string(ColumnType type);

// this function parses a column type from a string.
ColumnType column_type_from_string(const std::string& type);

// this function detects the type for a json value.
ColumnType detect_type(const nlohmann::json& value);

// this function keeps only basic scalar types directly.
nlohmann::json normalize_value(const nlohmann::json& value);
