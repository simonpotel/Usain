#pragma once

#include <filesystem>
#include <vector>

#include <nlohmann/json.hpp>

#include "Arch/Columns.hpp"

struct Database {
    std::vector<ColumnDef> columns;
    nlohmann::json rows;
};

// read all rows from the volume.
Database dump_database(const std::filesystem::path& volume_dir);
