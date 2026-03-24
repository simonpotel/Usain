#pragma once

#include <cstddef>

struct IngestionLimits {
    std::size_t max_file_size_bytes = 8 * 1024 * 1024;
    std::size_t max_depth = 64;
    std::size_t max_key_length = 256;
    std::size_t max_path_length = 2048;
    std::size_t max_nodes = 1'000'000;
};
