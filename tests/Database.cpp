#include <filesystem>
#include <vector>

#include <gtest/gtest.h>

#include "Arch/Database.hpp"
#include "System/Ingestion.hpp"

namespace {

struct TestArtifacts {
    std::filesystem::path volume_path;
    std::vector<std::filesystem::path> json_files;

    ~TestArtifacts() {
        std::error_code ec;
        for (const auto& file : json_files) {
            std::filesystem::remove(file, ec);
        }
        std::filesystem::remove_all(volume_path, ec);
    }
};

TestArtifacts make_test_artifacts(const std::string& suffix) {
    TestArtifacts artifacts;
    artifacts.volume_path = std::filesystem::temp_directory_path() / ("usain_volume_" + suffix);
    std::error_code ec;
    std::filesystem::remove_all(artifacts.volume_path, ec);
    std::filesystem::create_directories(artifacts.volume_path, ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot create test volume");
    }
    return artifacts;
}

std::filesystem::path sample_data_file(const std::string& file_name) {
    const auto project_root = std::filesystem::path(__FILE__).parent_path().parent_path();
    return project_root / "sample_data" / file_name;
}

}  // namespace

TEST(Database, IngestAddsColumnsAndStoresRows) {
    auto artifacts = make_test_artifacts("add_cols");
    const auto file_1 = sample_data_file("users_batch_1.json");
    const auto file_2 = sample_data_file("users_batch_2_new_column.json");

    ingest_json_file(artifacts.volume_path, file_1);
    ingest_json_file(artifacts.volume_path, file_2);
    const auto snapshot = dump_database(artifacts.volume_path);

    EXPECT_EQ(snapshot.rows.size(), 4);
    EXPECT_GE(snapshot.columns.size(), 6);

    bool has_email = false;
    for (const auto& c : snapshot.columns) {
        if (c.name == "email") {
            has_email = true;
            break;
        }
    }
    EXPECT_TRUE(has_email);
}

TEST(Database, IngestRejectsTypeMismatch) {
    auto artifacts = make_test_artifacts("type_mismatch");
    const auto file_ok = sample_data_file("users_batch_1.json");
    const auto file_bad = sample_data_file("users_bad_type.json");

    ingest_json_file(artifacts.volume_path, file_ok);
    EXPECT_THROW(ingest_json_file(artifacts.volume_path, file_bad), std::runtime_error);
}
