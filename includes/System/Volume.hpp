#pragma once

#include <filesystem>

// this file name stores all schema definitions.
inline constexpr const char* kSchemaFileName = "schema.bin";

// this file name stores all row payloads.
inline constexpr const char* kRowsFileName = "rows.bin";

// this function makes sure the volume directory exists.
void ensure_volume_exists(const std::filesystem::path& volume_dir);

// this function returns the schema file path.
inline std::filesystem::path schema_path(const std::filesystem::path& volume_dir) {
    return volume_dir / kSchemaFileName;
}

// this function returns the rows file path.
inline std::filesystem::path rows_path(const std::filesystem::path& volume_dir) {
    return volume_dir / kRowsFileName;
}
