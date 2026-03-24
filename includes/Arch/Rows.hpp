#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <nlohmann/json.hpp>

// this function serializes one row to binary.
inline std::vector<std::uint8_t> row_to_binary(const nlohmann::json& row) {
    return nlohmann::json::to_msgpack(row);
}

// this function deserializes one row from binary.
inline nlohmann::json row_from_binary(const std::vector<std::uint8_t>& bytes) {
    return nlohmann::json::from_msgpack(bytes);
}

// this function appends buffered rows to the volume.
void append_rows_binary(
    const std::filesystem::path& volume_dir,
    const std::vector<std::vector<std::uint8_t>>& buffered_rows
);

// this function reads all rows from the volume.
nlohmann::json read_all_rows(const std::filesystem::path& volume_dir);
