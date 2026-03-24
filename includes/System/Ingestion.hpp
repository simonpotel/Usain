#pragma once

#include <cstddef>
#include <filesystem>

struct IngestionLimits {
    std::size_t max_file_size_bytes = 8 * 1024 * 1024;
    std::size_t max_depth = 64;
    std::size_t max_key_length = 256;
    std::size_t max_path_length = 2048;
    std::size_t max_nodes = 1'000'000;
};

// ingest json rows into the volume with schema checks.
void ingest_json_file(
    const std::filesystem::path& volume_dir,
    const std::filesystem::path& json_file,
    const IngestionLimits& limits = {}
);
