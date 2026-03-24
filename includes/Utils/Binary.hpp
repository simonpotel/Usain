#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

// this function appends size-prefixed binary records to a file.
void append_binary_records(
    const std::filesystem::path& file_path,
    const std::vector<std::vector<std::uint8_t>>& records
);

// this function reads all size-prefixed binary records from a file.
std::vector<std::vector<std::uint8_t>> read_binary_records(const std::filesystem::path& file_path);
