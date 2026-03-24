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
    // to stay fast, we pack many records in one contiguous chunk before writing.
    constexpr std::size_t kFlushThresholdBytes = 4U * 1024U * 1024U;

    std::vector<std::uint8_t> chunk;
    chunk.reserve(kFlushThresholdBytes);

    for (const auto& record : records) {
        if (record.size() > std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error("Error: Binary record is too large");
        }
        const auto size = static_cast<std::uint32_t>(record.size());

        const std::size_t required = sizeof(size) + record.size();
        if (chunk.size() + required > kFlushThresholdBytes && !chunk.empty()) {
            out.write(reinterpret_cast<const char*>(chunk.data()), static_cast<std::streamsize>(chunk.size()));
            if (!out.good()) {
                throw std::runtime_error("Error: Failed while appending binary records");
            }
            chunk.clear();
        }

        const auto* size_ptr = reinterpret_cast<const std::uint8_t*>(&size);
        chunk.insert(chunk.end(), size_ptr, size_ptr + sizeof(size));
        chunk.insert(chunk.end(), record.begin(), record.end());
    }

    if (!chunk.empty()) {
        out.write(reinterpret_cast<const char*>(chunk.data()), static_cast<std::streamsize>(chunk.size()));
        if (!out.good()) {
            throw std::runtime_error("Error: Failed while appending binary records");
        }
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
