cmake_minimum_required(VERSION 3.20)
project(cmake_repo_auditor VERSION 1.0.0 LANGUAGES CXX)

# Keep UTF-8 source literals portable, including MSVC builds on Windows.
if(MSVC)
    add_compile_options(/utf-8)
endif()

option(SEC3_BUILD_TESTS "Build unit tests" ON)

add_library(sec3_core
    src/cmake_parser.cpp
)
target_include_directories(sec3_core PUBLIC include)
target_compile_features(sec3_core PUBLIC cxx_std_17)

add_executable(cmake-repo-auditor src/main.cpp)
target_link_libraries(cmake-repo-auditor PRIVATE sec3_core)

if(SEC3_BUILD_TESTS)
    include(CTest)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    add_executable(sec3_tests tests/cmake_parser_tests.cpp)
    target_link_libraries(sec3_tests PRIVATE sec3_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(sec3_tests)
endif()

