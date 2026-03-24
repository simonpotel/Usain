#include <iostream>
#include <stdexcept>

#include "Arch/Database.hpp"
#include "Data/Procedures/Gen.hpp"
#include "System/Ingestion.hpp"

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            std::cout << "Usage:\n";
            std::cout << "  Usain ingest <volume_dir> <input.json>\n";
            std::cout << "  Usain dump <volume_dir>\n";
            std::cout << "  Usain gen <volume_dir> [rows]\n";
            return 0;
        }

        const std::string command = argv[1];
        if (command == "ingest") {
            if (argc != 4) {
                throw std::runtime_error("Error: ingest expects <volume_dir> <input.json>");
            }
            ingest_json_file(argv[2], argv[3]);
            std::cout << "ingest done\n";
            return 0;
        }

        if (command == "dump") {
            if (argc != 3) {
                throw std::runtime_error("Error: dump expects <volume_dir>");
            }
            const auto snapshot = dump_database(argv[2]);
            nlohmann::json out;
            out["columns"] = nlohmann::json::array();
            for (const auto& c : snapshot.columns) {
                out["columns"].push_back({{"name", c.name}});
            }
            out["rows"] = snapshot.rows;
            std::cout << out.dump(2) << '\n';
            return 0;
        }

        if (command == "gen") {
            if (argc != 3 && argc != 4) {
                throw std::runtime_error("Error: gen expects <volume_dir> [rows]");
            }
            std::uint64_t rows = 1'000'000'000ULL;
            if (argc == 4) {
                try {
                    rows = std::stoull(argv[3]);
                } catch (...) {
                    throw std::runtime_error("Error: invalid rows value for gen");
                }
            }

            const auto report = generate_rows_procedure(argv[2], rows);
            std::cout << "gen done\n";
            std::cout << "target_rows=" << report.target_rows << '\n';
            std::cout << "rows_written=" << report.rows_written << '\n';
            std::cout << "record_size_bytes=" << report.record_size_bytes << '\n';
            std::cout << "expected_total_bytes=" << report.expected_total_bytes << '\n';
            std::cout << "expected_total_mo=" << report.expected_total_mo << '\n';
            std::cout << "bytes_on_disk=" << report.bytes_on_disk << '\n';
            std::cout << "elapsed_ms=" << report.elapsed_ms << '\n';
            std::cout << "rows_per_sec=" << report.rows_per_sec << '\n';
            return 0;
        }

        throw std::runtime_error("Error: Unknown command");
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
