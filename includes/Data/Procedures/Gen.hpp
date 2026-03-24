#pragma once

#include <cstdint>
#include <filesystem>

struct GenReport {
    std::uint64_t target_rows = 0;
    std::uint64_t rows_written = 0;
    std::uint64_t record_size_bytes = 0;
    std::uint64_t expected_total_bytes = 0;
    double expected_total_mo = 0.0;
    std::uint64_t bytes_on_disk = 0;
    std::uint64_t elapsed_ms = 0;
    double rows_per_sec = 0.0;
};

// generate repeated rows directly in rows.bin and return size/speed stats.
GenReport generate_rows_procedure(
    const std::filesystem::path& volume_dir,
    std::uint64_t target_rows = 1'000'000'000ULL
);
