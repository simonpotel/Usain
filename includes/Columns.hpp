#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>
#include <nlohmann/json.hpp>

using ColumnSet = std::unordered_set<std::string>;

struct IngestionLimits {
    std::size_t max_file_size_bytes = 8 * 1024 * 1024;
    std::size_t max_depth = 64;
    std::size_t max_key_length = 256;
    std::size_t max_path_length = 2048;
    std::size_t max_nodes = 1'000'000;
};

// deduce all columns and subcolumns from one json value.
ColumnSet deduce_columns(const nlohmann::json& value, const IngestionLimits& limits = {});

// parse one json file and deduce its columns.
ColumnSet get_columns(
    const std::filesystem::path& file_path,
    const IngestionLimits& limits = {}
);
