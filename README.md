# Usain

## Requirements

- CMake (3.28+)
- C++ compiler with C++23 support

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/Usain
```


## Tests:
- `ctest --test-dir build --output-on-failure`

## Benchmarks

How to generate benchmark tables:

```bash
# 1) build project
cmake -S . -B build
cmake --build build

# 2) run benchmark test (prints markdown tables)
USAIN_RUN_BENCHMARKS=1 ./build/BenchmarksTests --gtest_filter=Benchmarks.IngestionAndDumpTables
```

Latest benchmark values:

### Ingestion benchmark table
| lines_ingested | time_write_ms | elapsed_ms | size_bytes | size_mo |
|---:|---:|---:|---:|---:|
| 100000 | 118 | 118 | 4300000 | 4.1008 |
| 500000 | 312 | 312 | 21500000 | 20.504 |
| 1000000 | 622 | 622 | 43000000 | 41.008 |
| 10000000 | 6304 | 6304 | 430000000 | 410.08 |

### Dump benchmark table
| lines_loaded | dump_elapsed_ms |
|---:|---:|
| 50000 | 328 |
| 100000 | 644 |
| 500000 | 3196 |
| 1000000 | 6498 |

## Commands

```bash
# ingest rows from json into a local volume
./build/Usain ingest ./volume ./data.json

# dump all stored rows and columns
./build/Usain dump ./volume

# generate synthetic rows and print size/speed report
./build/Usain gen ./volume 1000000
```

## Quick test commands

```bash
# 1) start from a clean local volume
rm -rf ./volume

# 2) ingest first batch
./build/Usain ingest ./volume ./sample_data/users_batch_1.json

# 3) ingest second batch (adds new column: email)
./build/Usain ingest ./volume ./sample_data/users_batch_2_new_column.json

# 4) dump full database content
./build/Usain dump ./volume

# 5) test type mismatch (should fail because id becomes string)
./build/Usain ingest ./volume ./sample_data/users_bad_type.json
```

# Documentation

## Ingestion

Ingestion code is in `src/System/Ingestion.cpp`
Header is `includes/System/Ingestion.hpp`

Rules simple:
- Input must be json array of rows
- Rows ingest one by one
- If new column comes, we add it in schema
- If same column but different type, we throw error

Limits:
- Max file size: 8 MB
- Max json depth: 64
- Max key length: 256
- Max path length: 2048
- Max visited nodes: 1,000,000

## Binary

Binary helpers are in:
- `includes/Utils/Binary.hpp`
- `src/Utils/Binary.cpp`

We store payload with binary msgpack.
We store records size + payload.

## Volume

Volume paths/helpers are in:
- `includes/System/Volume.hpp`
- `src/System/Volume.cpp`

Volume files:
- `schema.bin`
- `rows.bin`

## Types handled

Types are in:
- `includes/Data/Types.hpp`
- `src/Data/Types.cpp`

Basic types handled:
- `null`
- `bool`
- `int64`
- `double`
- `string`

If complex json value, we save as string json dump.

## Database

Database logic and dump:
- `includes/Arch/Database.hpp`
- `src/Arch/Database.cpp`

Columns and rows arch:
- `includes/Arch/Columns.hpp`
- `src/Arch/Columns.cpp`
- `includes/Arch/Rows.hpp`
- `src/Arch/Rows.cpp`
