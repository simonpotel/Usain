#include "System/Volume.hpp"

#include <stdexcept>

void ensure_volume_exists(const std::filesystem::path& volume_dir) {
    std::error_code ec;
    std::filesystem::create_directories(volume_dir, ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot create volume directory: " + volume_dir.string());
    }
}
