# Usain

A C++23 command-line row store that ingests JSON files into a local binary volume and deduces the column schema as rows arrive.

![C++](https://img.shields.io/badge/C++-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![nlohmann/json](https://img.shields.io/badge/nlohmann%2Fjson-000000?style=for-the-badge&logo=json&logoColor=white)
![GoogleTest](https://img.shields.io/badge/GoogleTest-4285F4?style=for-the-badge&logo=google&logoColor=white)

---

## Table of Contents

- [Stack](#stack)
- [Features](#features)
- [Installation](#installation)
- [Usage](#usage)
- [Project Structure](#project-structure)
- [Documentation](#documentation)
- [Glossary](#glossary)
- [License](#license)

---

## Stack

| Layer | Technology | Version |
|---|---|---|
| Language | C++ | 23 |
| Build | CMake | 3.28+ |
| JSON and MessagePack | nlohmann/json | 3.11.3 |
| Tests | GoogleTest | 1.15.2 |

---

## Features

- **JSON ingestion** — `ingest` appends a JSON array of row objects to a volume.
- **Growing schema** — a new key adds a column; a value whose type differs from its column is rejected.
- **Nested objects** — nested keys become dotted columns, such as `meta.country`.
- **Size limit** — a file that is too large is rejected before it is parsed.
- **Full dump** — `dump` prints the column names and every row as JSON.
- **Synthetic load** — `gen` writes copies of one fixed row and reports size and speed.

---

## Installation

Prerequisites: CMake 3.28+ and a compiler with C++23 support, both set in [CMakeLists.txt](CMakeLists.txt), plus Git and network access for the first configure, which downloads the libraries.

```bash
git clone https://github.com/simonpotel/Usain.git
cd Usain
cmake -S . -B build
cmake --build build
```

This builds the `Usain` executable and the test executables in `build/`.

---

## Usage

| Command | Description |
|---|---|
| `./build/Usain` | Print the command list |
| `./build/Usain ingest <volume_dir> <input.json>` | Ingest rows from a JSON file, creating the volume if needed |
| `./build/Usain dump <volume_dir>` | Print the columns and rows |
| `./build/Usain gen <volume_dir> [rows]` | Append synthetic rows and print a report |
| `ctest --test-dir build --output-on-failure` | Run the tests |
| `USAIN_RUN_BENCHMARKS=1 ./build/BenchmarksTests` | Run the benchmarks and print their tables |

> **Warning:** without `[rows]`, `gen` writes 1,000,000,000 rows, about 43 GB.

Try it with the sample data:

```bash
# start from a clean volume
rm -rf ./volume

# ingest a first batch, then a second one that adds the email column
./build/Usain ingest ./volume ./sample_data/users_batch_1.json
./build/Usain ingest ./volume ./sample_data/users_batch_2_new_column.json

# print the whole database
./build/Usain dump ./volume

# fails: id is a string here, and an int64 in the volume
./build/Usain ingest ./volume ./sample_data/users_bad_type.json
```

---

## Project Structure

| Folder | Role |
|---|---|
| `includes/` | Headers, one per module |
| `src/` | Implementations, in the same layout as `includes/` |
| `tests/` | Unit tests and benchmarks |
| `sample_data/` | JSON files used by the walkthrough and the tests |

---

## Documentation

| Document | Content |
|---|---|
| [DOCUMENTATION.md](DOCUMENTATION.md) | Map of the code, storage format, limits, known behaviors and benchmarks |
| [AGENTS.md](AGENTS.md) | Rules the code follows |

---

## Glossary

| Term | Definition |
|---|---|
| Volume | Directory that holds one database |
| Schema | Names and types of the columns known to a volume |
| Column | Flattened path of a value in a row, such as `meta.age` |
| Row | One JSON object of the ingested array |
| Record | One stored row: its size followed by its MessagePack payload |

---

## License

Released under the MIT License. See [LICENSE](LICENSE).
