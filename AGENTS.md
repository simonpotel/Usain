# Rules

What the code must be. What exists today is in [DOCUMENTATION.md](DOCUMENTATION.md).

## Shape

- A module is a header in `includes/` and a source at the same path in `src/`.
- `main.cpp` only parses arguments, calls one function per command and prints the result. Logic lives in modules, so tests can call it without the program.
- `Arch` holds the database model, `Data` the types and data procedures, `System` the volume and ingestion, `Utils` helpers that know nothing of the database.
- Functions used by a single source file stay in its anonymous namespace.

## Code

- Types are `PascalCase`, functions and variables `snake_case`, constants `kPascalCase`.
- Includes of the project are written from `includes/`, such as `"Arch/Rows.hpp"`.
- Errors are `std::runtime_error` with a message starting with `Error: `; `main.cpp` is the only place that prints them.
- JSON from a file is walked with an explicit stack, not recursion: its depth is chosen by the input.
- Input limits are checked before the first write, so a file over a limit leaves the volume's data untouched.
- Rows are written through `append_binary_records`, the only writer of the record format.

## Delivery

- A new source file is added to every CMake target that needs it.
- Dependencies are pinned to a tag in `CMakeLists.txt`.
- Volumes and build output are never committed.

## Tests

- A behavior change comes with a GoogleTest test in `tests/`.
- Tests write only to the temporary directory and remove what they create.
- Benchmarks do not run by default.

## Documentation

- A change that makes a document false updates it in the same change.
- Each fact has one place: rules here, the map in `DOCUMENTATION.md`, presentation and commands in `README.md`.
- A new source file is named in the map.
