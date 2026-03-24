#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>

#include <nlohmann/json.hpp>

#include "Data/Types.hpp"
#include "System/Ingestion.hpp"

using ColumnSet = std::unordered_set<std::string>;

struct ColumnDef {
    std::string name;
    ColumnType type;
};

// deduce all columns and subcolumns from one json value.
ColumnSet deduce_columns(const nlohmann::json& value, const IngestionLimits& limits = {});

// parse one json file and deduce its columns.
ColumnSet get_columns(const std::filesystem::path& file_path, const IngestionLimits& limits = {});
