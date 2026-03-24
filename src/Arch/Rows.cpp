#include "Arch/Rows.hpp"

#include "System/Volume.hpp"
#include "Utils/Binary.hpp"

void append_rows_binary(
    const std::filesystem::path& volume_dir,
    const std::vector<std::vector<std::uint8_t>>& buffered_rows
) {
    append_binary_records(rows_path(volume_dir), buffered_rows);
}

nlohmann::json read_all_rows(const std::filesystem::path& volume_dir) {
    const auto records = read_binary_records(rows_path(volume_dir));
    nlohmann::json rows = nlohmann::json::array();
    for (const auto& record : records) {
        rows.push_back(row_from_binary(record));
    }
    return rows;
}
