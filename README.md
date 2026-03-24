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

# Documentation

---

## Columns

This project can read JSON and deduce columns, including nested subcolumns.

Rules:
- object keys become columns: `user.id`
- nested objects use dot notation: `user.profile.name`
- arrays add `[]`: `events[]`
- nested values in arrays keep path: `events[].type`

Limits:
- max file size: 8 MB
- max json depth: 64
- max key length: 256
- max path length: 2048
- max visited nodes: 1,000,000

If we reach limits or rules not respected, the code throws `std::runtime_error`.
You can test using `./ColumnsTest` on Linux after generation.
Edit limits of ingestion/parsing here : `includes/Ingestion.hpp` 