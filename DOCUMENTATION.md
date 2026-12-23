# Documentation

What the code is today. The rules it follows are in [AGENTS.md](AGENTS.md); how to build and run it is in the [README](README.md).

## Entry point

| Kind | Name | What it is |
|---|---|---|
| Program | `main.cpp` | Parses the arguments, runs one command and prints its result; on error, prints the message to stderr and exits with 1 |

## Arch

| Kind | Name | What it is |
|---|---|---|
| Header | `includes/Arch/Columns.hpp` | `ColumnDef` (name and type), `ColumnSet`, and the column deduction functions |
| Source | `src/Arch/Columns.cpp` | `deduce_columns` walks a JSON value, collects its paths and enforces the structural limits; `get_columns` does the same from a file |
| Header | `includes/Arch/Rows.hpp` | Conversion of one row to and from MessagePack, and row storage functions |
| Source | `src/Arch/Rows.cpp` | `append_rows_binary` and `read_all_rows`, on the rows file of a volume |
| Header | `includes/Arch/Database.hpp` | `Database`, a snapshot of columns and rows |
| Source | `src/Arch/Database.cpp` | `dump_database` loads the schema and every row into memory |

## Data

| Kind | Name | What it is |
|---|---|---|
| Header | `includes/Data/Types.hpp` | `ColumnType` and its functions |
| Source | `src/Data/Types.cpp` | Type names, type detection, and `normalize_value`, which turns a complex value into a JSON string |
| Header | `includes/Data/Procedures/Gen.hpp` | `GenReport`, the size and speed report of a generation |
| Source | `src/Data/Procedures/Gen.cpp` | `generate_rows_procedure` appends copies of one fixed row in batches |

## System

| Kind | Name | What it is |
|---|---|---|
| Header | `includes/System/Ingestion.hpp` | `IngestionLimits` and the ingestion function |
| Source | `src/System/Ingestion.cpp` | `ingest_json_file` checks the input, flattens each row, extends the schema and appends the rows |
| Header | `includes/System/Volume.hpp` | Names and paths of the volume files |
| Source | `src/System/Volume.cpp` | `ensure_volume_exists` creates the volume directory |

## Utils

| Kind | Name | What it is |
|---|---|---|
| Header | `includes/Utils/Binary.hpp` | Functions on files of size-prefixed records |
| Source | `src/Utils/Binary.cpp` | `append_binary_records` groups records into chunks before writing; `read_binary_records` reads them all and rejects corrupted sizes |

## Storage format

| File | Content |
|---|---|
| `schema.bin` | One MessagePack object: a version, and the name and type of each column |
| `rows.bin` | Records one after the other: a `uint32` size in the byte order of the machine, then the MessagePack row |

## Column types

| Type | JSON value |
|---|---|
| `null` | Null |
| `bool` | Boolean |
| `int64` | Integer |
| `double` | Floating-point number |
| `string` | String, or an array stored as its JSON text |

Objects have no type: they are flattened into one column per nested value. An array is stored in a column whose name ends with `[]`.

## Ingestion limits

Defaults of `IngestionLimits`. `ingest` only enforces the file size; the other limits are enforced by `deduce_columns` and `get_columns`, which no command calls:

| Limit | Default |
|---|---|
| File size | 8 MiB |
| Depth | 64 |
| Key length | 256 bytes |
| Path length | 2,048 bytes |
| Visited nodes | 1,000,000 |

Depth, paths and nodes are counted from the root of the JSON value, so in an array of rows a path starts with `[].`.

## Ideas the code assumes

- **A type never changes.** The first value of a column sets its type. A column first seen as `null` therefore only accepts `null`, and an integer is rejected in a `double` column.
- **Ingestion is not a transaction.** Rows are appended in groups, and the schema is written last. When a row is rejected for its type, groups already appended stay in `rows.bin` and the schema is not updated.
- **`gen` measures writing, not ingestion.** It appends rows directly, without a schema: on a new volume, `dump` then prints rows and no columns.
- **A dump fits in memory.** All rows are loaded before anything is printed.

## Benchmarks

`tests/Benchmarks.cpp` is skipped unless `USAIN_RUN_BENCHMARKS=1`. The values below were committed on 2026-03-24; the machine was not recorded.

Writing with `gen`, without JSON parsing or schema checks. The program prints this table as "Ingestion benchmark table":

| Rows | Time (ms) | Size (bytes) | Size (MiB) |
|---|---|---|---|
| 100000 | 118 | 4300000 | 4.1008 |
| 500000 | 312 | 21500000 | 20.504 |
| 1000000 | 622 | 43000000 | 41.008 |
| 10000000 | 6304 | 430000000 | 410.08 |

Loading with `dump_database`, without printing:

| Rows | Time (ms) |
|---|---|
| 50000 | 328 |
| 100000 | 644 |
| 500000 | 3196 |
| 1000000 | 6498 |
