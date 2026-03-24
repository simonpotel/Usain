#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include "Columns.hpp"

TEST(Columns, DeducesNestedObjectAndArrayColumns) {
    const nlohmann::json input = {
        {"id", 10},
        {"profile", {{"name", "sam"}, {"age", 42}}},
        {"events", {{{"type", "click"}, {"meta", {{"x", 1}, {"y", 2}}}}}}
    };

    const ColumnSet columns = deduce_columns(input);

    EXPECT_TRUE(columns.contains("id"));
    EXPECT_TRUE(columns.contains("profile"));
    EXPECT_TRUE(columns.contains("profile.name"));
    EXPECT_TRUE(columns.contains("profile.age"));
    EXPECT_TRUE(columns.contains("events"));
    EXPECT_TRUE(columns.contains("events[]"));
    EXPECT_TRUE(columns.contains("events[].type"));
    EXPECT_TRUE(columns.contains("events[].meta"));
    EXPECT_TRUE(columns.contains("events[].meta.x"));
    EXPECT_TRUE(columns.contains("events[].meta.y"));
}

TEST(Columns, DeducesColumnsFromJsonFile) {
    const std::filesystem::path temp_file = std::filesystem::temp_directory_path() / "usain_columns_test.json";
    {
        std::ofstream out(temp_file);
        out << R"({
            "user": {
                "id": 1,
                "tags": ["a", "b"]
            }
        })";
    }

    const ColumnSet columns = get_columns(temp_file);

    EXPECT_TRUE(columns.contains("user"));
    EXPECT_TRUE(columns.contains("user.id"));
    EXPECT_TRUE(columns.contains("user.tags"));
    EXPECT_TRUE(columns.contains("user.tags[]"));

    std::error_code ec;
    std::filesystem::remove(temp_file, ec);
}

TEST(Columns, ThrowsErrorMessageForInvalidJson) {
    const std::filesystem::path temp_file = std::filesystem::temp_directory_path() / "usain_invalid_json_test.json";
    {
        std::ofstream out(temp_file);
        out << R"({"user": [1,2,})";
    }

    try {
        (void)get_columns(temp_file);
        FAIL() << "expected throw";
    } catch (const std::runtime_error& ex) {
        const std::string message = ex.what();
        EXPECT_TRUE(message.rfind("Error:", 0) == 0);
    }

    std::error_code ec;
    std::filesystem::remove(temp_file, ec);
}

TEST(Columns, RejectsTooDeepNestedJson) {
    nlohmann::json deep = 1;
    for (int i = 0; i < 12; ++i) {
        deep = nlohmann::json{{"k", deep}};
    }

    IngestionLimits limits;
    limits.max_depth = 8;

    EXPECT_THROW(
        {
            try {
                (void)deduce_columns(deep, limits);
            } catch (const std::runtime_error& ex) {
                const std::string message = ex.what();
                EXPECT_TRUE(message.rfind("Error:", 0) == 0);
                throw;
            }
        },
        std::runtime_error
    );
}
