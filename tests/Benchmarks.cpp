#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "Arch/Database.hpp"
#include "Data/Procedures/Gen.hpp"

namespace {

struct BenchVolume {
    std::filesystem::path path;

    ~BenchVolume() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

BenchVolume make_bench_volume(const std::string& suffix) {
    BenchVolume out;
    out.path = std::filesystem::temp_directory_path() / ("usain_bench_" + suffix);
    std::error_code ec;
    std::filesystem::remove_all(out.path, ec);
    std::filesystem::create_directories(out.path, ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot create benchmark volume");
    }
    return out;
}

}  // namespace

TEST(Benchmarks, IngestionAndDumpTables) {
    const char* run_flag = std::getenv("USAIN_RUN_BENCHMARKS");
    if (run_flag == nullptr || std::string(run_flag) != "1") {
        GTEST_SKIP() << "set USAIN_RUN_BENCHMARKS=1 to run benchmark tables";
    }

    const std::vector<std::uint64_t> ingest_rows = {
        100'000ULL,
        500'000ULL,
        1'000'000ULL,
        10'000'000ULL
    };

    std::cout << "\n## Ingestion benchmark table\n";
    std::cout << "| lines_ingested | time_write_ms | elapsed_ms | size_bytes | size_mo |\n";
    std::cout << "|---:|---:|---:|---:|---:|\n";

    for (const auto rows : ingest_rows) {
        auto volume = make_bench_volume("ingest_" + std::to_string(rows));
        const auto report = generate_rows_procedure(volume.path, rows);

        std::cout << "| " << report.rows_written
                  << " | " << report.elapsed_ms
                  << " | " << report.elapsed_ms
                  << " | " << report.bytes_on_disk
                  << " | " << report.expected_total_mo
                  << " |\n";
    }

    const std::vector<std::uint64_t> dump_rows = {
        50'000ULL,
        100'000ULL,
        500'000ULL,
        1'000'000ULL
    };

    std::cout << "\n## Dump benchmark table\n";
    std::cout << "| lines_loaded | dump_elapsed_ms |\n";
    std::cout << "|---:|---:|\n";

    for (const auto rows : dump_rows) {
        auto volume = make_bench_volume("dump_" + std::to_string(rows));
        (void)generate_rows_procedure(volume.path, rows);

        const auto t0 = std::chrono::steady_clock::now();
        const auto db = dump_database(volume.path);
        const auto t1 = std::chrono::steady_clock::now();
        const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();

        EXPECT_EQ(db.rows.size(), rows);
        std::cout << "| " << rows << " | " << elapsed_ms << " |\n";
    }
}
