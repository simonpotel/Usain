cmake_minimum_required(VERSION 3.28)

project(Usain VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(Usain
    main.cpp
    src/greeting.cpp
    src/Arch/Columns.cpp
    src/Arch/Database.cpp
    src/Arch/Rows.cpp
    src/Data/Procedures/Gen.cpp
    src/Data/Types.cpp
    src/System/Ingestion.cpp
    src/System/Volume.cpp
    src/Utils/Binary.cpp
)

target_include_directories(Usain PRIVATE includes)
target_link_libraries(Usain PRIVATE nlohmann_json::nlohmann_json)

include(CTest)
if(BUILD_TESTING)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.15.2
    )
    FetchContent_MakeAvailable(googletest)

    add_executable(ColumnsTests
        tests/Columns.cpp
        src/Arch/Columns.cpp
    )
    target_include_directories(ColumnsTests PRIVATE includes)
    target_link_libraries(ColumnsTests PRIVATE GTest::gtest_main nlohmann_json::nlohmann_json)

    include(GoogleTest)
    gtest_discover_tests(ColumnsTests)

    add_executable(DatabaseTests
        tests/Database.cpp
        src/Arch/Database.cpp
        src/Arch/Rows.cpp
        src/Data/Types.cpp
        src/System/Ingestion.cpp
        src/System/Volume.cpp
        src/Utils/Binary.cpp
    )
    target_include_directories(DatabaseTests PRIVATE includes)
    target_link_libraries(DatabaseTests PRIVATE GTest::gtest_main nlohmann_json::nlohmann_json)
    gtest_discover_tests(DatabaseTests)

    add_executable(BenchmarksTests
        tests/Benchmarks.cpp
        src/Arch/Database.cpp
        src/Arch/Rows.cpp
        src/Data/Procedures/Gen.cpp
        src/Data/Types.cpp
        src/System/Volume.cpp
        src/Utils/Binary.cpp
    )
    target_include_directories(BenchmarksTests PRIVATE includes)
    target_link_libraries(BenchmarksTests PRIVATE GTest::gtest_main nlohmann_json::nlohmann_json)
    gtest_discover_tests(BenchmarksTests)
endif()
