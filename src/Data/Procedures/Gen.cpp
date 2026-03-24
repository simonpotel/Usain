#include "Data/Procedures/Gen.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <vector>

#include <nlohmann/json.hpp>

#include "System/Volume.hpp"
#include "Utils/Binary.hpp"

GenReport generate_rows_procedure(const std::filesystem::path& volume_dir, const std::uint64_t target_rows) {
    ensure_volume_exists(volume_dir);

    nlohmann::json row = {
        {"id", 1},
        {"name", "load_test"},
        {"active", true},
        {"score", 42.25}
    };

    const auto row_binary = nlohmann::json::to_msgpack(row);
    const std::uint64_t one_record_size = static_cast<std::uint64_t>(sizeof(std::uint32_t) + row_binary.size());
    const std::uint64_t expected_total_size = one_record_size * target_rows;

    // we use one append API only: append_binary_records.
    // to stay fast we prepare a reusable batch with the same binary row.
    constexpr std::size_t kBatchSize = 100'000;
    std::vector<std::vector<std::uint8_t>> batch;
    batch.reserve(kBatchSize);
    for (std::size_t i = 0; i < kBatchSize; ++i) {
        batch.push_back(row_binary);
    }

    const auto t0 = std::chrono::steady_clock::now();
    std::uint64_t written = 0;
    while (written < target_rows) {
        const auto remaining = target_rows - written;
        const auto take = static_cast<std::size_t>(std::min<std::uint64_t>(remaining, kBatchSize));
        if (take == batch.size()) {
            append_binary_records(rows_path(volume_dir), batch);
        } else {
            std::vector<std::vector<std::uint8_t>> tail(batch.begin(), batch.begin() + static_cast<std::ptrdiff_t>(take));
            append_binary_records(rows_path(volume_dir), tail);
        }
        written += static_cast<std::uint64_t>(take);
    }
    const auto t1 = std::chrono::steady_clock::now();

    std::error_code ec;
    const auto bytes_on_disk = std::filesystem::file_size(rows_path(volume_dir), ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot read generated rows file size");
    }

    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
    const double seconds = static_cast<double>(ms) / 1000.0;

    GenReport out;
    out.target_rows = target_rows;
    out.rows_written = written;
    out.record_size_bytes = one_record_size;
    out.expected_total_bytes = expected_total_size;
    out.expected_total_mo = static_cast<double>(expected_total_size) / (1024.0 * 1024.0);
    out.bytes_on_disk = bytes_on_disk;
    out.elapsed_ms = static_cast<std::uint64_t>(ms);
    out.rows_per_sec = seconds > 0.0 ? static_cast<double>(target_rows) / seconds : 0.0;
    return out;
}
