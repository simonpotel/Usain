#include "Utils/Binary.hpp"

#include <limits>
#include <fstream>
#include <stdexcept>

void append_binary_records(
    const std::filesystem::path& file_path,
    const std::vector<std::vector<std::uint8_t>>& records
) {
    if (records.empty()) {
        return;
    }

    std::ofstream out(file_path, std::ios::binary | std::ios::app);
    if (!out.is_open()) {
        throw std::runtime_error("Error: Cannot open binary file for append");
    }

    // we store each record as [u32 size][payload].
    for (const auto& record : records) {
        if (record.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("Error: Binary record is too large");
        }
        const auto size = static_cast<std::uint32_t>(record.size());
        out.write(reinterpret_cast<const char*>(&size), sizeof(size));
        out.write(reinterpret_cast<const char*>(record.data()), static_cast<std::streamsize>(record.size()));
    }
}

std::vector<std::vector<std::uint8_t>> read_binary_records(const std::filesystem::path& file_path) {
    std::vector<std::vector<std::uint8_t>> records;
    if (!std::filesystem::exists(file_path)) {
        return records;
    }

    std::ifstream in(file_path, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("Error: Cannot open binary file");
    }

    // hard upper bound avoids huge allocation on corrupted data.
    constexpr std::uint32_t kMaxRecordSize = 64U * 1024U * 1024U;

    while (true) {
        std::uint32_t size = 0;
        in.read(reinterpret_cast<char*>(&size), sizeof(size));
        if (in.eof()) {
            break;
        }
        if (!in.good()) {
            throw std::runtime_error("Error: Failed while reading binary record size");
        }
        if (size == 0) {
            throw std::runtime_error("Error: Corrupted binary record with zero size");
        }
        if (size > kMaxRecordSize) {
            throw std::runtime_error("Error: Corrupted binary record with invalid size");
        }

        std::vector<std::uint8_t> payload(size);
        in.read(reinterpret_cast<char*>(payload.data()), static_cast<std::streamsize>(payload.size()));
        if (!in.good()) {
            throw std::runtime_error("Error: Failed while reading binary record payload");
        }
        records.push_back(std::move(payload));
    }

    return records;
}
