#include "System/Ingestion.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include "Arch/Columns.hpp"
#include "Arch/Rows.hpp"
#include "Data/Types.hpp"
#include "System/Volume.hpp"

namespace {

constexpr std::uint32_t kSchemaVersion = 1;
constexpr std::size_t kBufferFlushSize = 256;

std::vector<ColumnDef> read_schema(const std::filesystem::path& volume_dir) {
    // missing schema means first ingest on a fresh volume.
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

    // schema is one msgpack object with version + columns.
    const auto schema_json = nlohmann::json::from_msgpack(bytes);
    if (!schema_json.is_object()) {
        throw std::runtime_error("Error: Invalid schema format");
    }
    if (schema_json.value("version", 0U) != kSchemaVersion) {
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

void write_schema(const std::filesystem::path& volume_dir, const std::vector<ColumnDef>& columns) {
    // schema write is atomic enough for this simple project: truncate + write once.
    nlohmann::json schema_json;
    schema_json["version"] = kSchemaVersion;
    schema_json["columns"] = nlohmann::json::array();
    for (const auto& c : columns) {
        schema_json["columns"].push_back({{"name", c.name}, {"type", column_type_to_string(c.type)}});
    }

    const auto bytes = nlohmann::json::to_msgpack(schema_json);
    std::ofstream out(schema_path(volume_dir), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("Error: Cannot write schema file");
    }
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

std::unordered_map<std::string, nlohmann::json> flatten_row(const nlohmann::json& row) {
    if (!row.is_object()) {
        throw std::runtime_error("Error: Each row must be a json object");
    }

    // using an iterative stack avoids deep recursion issues.
    std::unordered_map<std::string, nlohmann::json> flat;
    flat.reserve(row.size() * 2);
    std::vector<std::pair<const nlohmann::json*, std::string>> stack;
    stack.reserve(row.size() * 2);

    for (auto it = row.cbegin(); it != row.cend(); ++it) {
        stack.push_back({&it.value(), it.key()});
    }

    while (!stack.empty()) {
        auto [node, prefix] = std::move(stack.back());
        stack.pop_back();

        if (node->is_object()) {
            for (auto it = node->cbegin(); it != node->cend(); ++it) {
                const std::string next = prefix.empty() ? it.key() : (prefix + "." + it.key());
                stack.push_back({&it.value(), next});
            }
        } else if (node->is_array()) {
            const std::string key = prefix.empty() ? "[]" : (prefix + "[]");
            flat[key] = normalize_value(*node);
        } else if (!prefix.empty()) {
            flat[prefix] = normalize_value(*node);
        }
    }

    return flat;
}

void validate_input_file(const std::filesystem::path& json_file, const IngestionLimits& limits) {
    // quick validation before any parse work.
    if (!std::filesystem::exists(json_file)) {
        throw std::runtime_error("Error: JSON file does not exist: " + json_file.string());
    }
    if (!std::filesystem::is_regular_file(json_file)) {
        throw std::runtime_error("Error: Input must be a regular file: " + json_file.string());
    }
    std::error_code ec;
    const auto size = std::filesystem::file_size(json_file, ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot read file size");
    }
    if (size > limits.max_file_size_bytes) {
        throw std::runtime_error("Error: JSON file is too large");
    }
}

}  // namespace

void ingest_json_file(const std::filesystem::path& volume_dir, const std::filesystem::path& json_file, const IngestionLimits& limits) {
    // ensure target storage is available and input is safe to read.
    ensure_volume_exists(volume_dir);
    validate_input_file(json_file, limits);

    std::ifstream in(json_file, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Error: Failed to open json file for ingest");
    }

    nlohmann::json payload;
    try {
        in >> payload;
    } catch (const nlohmann::json::parse_error& ex) {
        throw std::runtime_error(std::string("Error: Invalid json content: ") + ex.what());
    }
    // simple ingest contract: array of row objects.
    if (!payload.is_array()) {
        throw std::runtime_error("Error: Ingest input must be a json array of rows");
    }

    std::vector<ColumnDef> columns = read_schema(volume_dir);
    std::unordered_map<std::string, std::size_t> schema_index;
    schema_index.reserve(columns.size() * 2);
    for (std::size_t i = 0; i < columns.size(); ++i) {
        schema_index[columns[i].name] = i;
    }

    // small ram buffer reduces fs writes while keeping memory bounded.
    std::vector<std::vector<std::uint8_t>> buffered_rows;
    buffered_rows.reserve(kBufferFlushSize);

    for (const auto& row : payload) {
        const auto flat = flatten_row(row);
        nlohmann::json stored_row = nlohmann::json::object();

        for (const auto& [name, value] : flat) {
            const ColumnType current_type = detect_type(value);
            const auto it = schema_index.find(name);
            if (it == schema_index.end()) {
                // new column discovered at runtime: add to schema.
                schema_index[name] = columns.size();
                columns.push_back(ColumnDef{.name = name, .type = current_type});
            } else if (columns[it->second].type != current_type) {
                throw std::runtime_error(
                    "Error: Type mismatch for column '" + name + "' expected " +
                    column_type_to_string(columns[it->second].type) + " got " + column_type_to_string(current_type)
                );
            }
            stored_row[name] = value;
        }

        buffered_rows.push_back(row_to_binary(stored_row));
        if (buffered_rows.size() >= kBufferFlushSize) {
            append_rows_binary(volume_dir, buffered_rows);
            buffered_rows.clear();
        }
    }

    append_rows_binary(volume_dir, buffered_rows);
    write_schema(volume_dir, columns);
}
