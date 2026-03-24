#include "Arch/Database.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>

#include "Arch/Rows.hpp"
#include "Data/Types.hpp"
#include "System/Volume.hpp"

namespace {

constexpr std::uint32_t kSchemaVersion = 1;

std::vector<ColumnDef> read_schema(const std::filesystem::path& volume_dir) {
    // if schema is missing, database is considered empty.
    const auto path = schema_path(volume_dir);
    if (!std::filesystem::exists(path)) {
        return {};
    }

    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Error: Cannot open schema file");
    }

    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (bytes.empty()) {
        return {};
    }

    // schema is stored as one msgpack json object.
    const auto schema_json = nlohmann::json::from_msgpack(bytes);
    if (!schema_json.is_object()) {
        throw std::runtime_error("Error: Invalid schema format");
    }
    const auto version = schema_json.value("version", 0U);
    if (version != kSchemaVersion) {
        throw std::runtime_error("Error: Unsupported schema version");
    }
    if (!schema_json.contains("columns") || !schema_json.at("columns").is_array()) {
        throw std::runtime_error("Error: Invalid schema columns format");
    }

    std::vector<ColumnDef> columns;
    columns.reserve(schema_json.at("columns").size());
    for (const auto& c : schema_json.at("columns")) {
        columns.push_back(ColumnDef{
            .name = c.at("name").get<std::string>(),
            .type = column_type_from_string(c.at("type").get<std::string>())
        });
    }
    return columns;
}

}  // namespace

Database dump_database(const std::filesystem::path& volume_dir) {
    Database out;
    // dump combines schema + all persisted rows.
    out.columns = read_schema(volume_dir);
    out.rows = read_all_rows(volume_dir);
    return out;
}
