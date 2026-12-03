project(solution03)

add_executable(y2026_solution03 main.cpp)

target_link_libraries(y2026_solution03 aoc_utils)

set_target_properties(y2026_solution03 PROPERTIES
    OUTPUT_NAME solution03
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

if(AOC_BUILD_TESTS)
    add_executable(y2026_solution03_test test.cpp)
    target_link_libraries(y2026_solution03_test PRIVATE aoc_utils GTest::gtest_main)
    target_compile_definitions(y2026_solution03_test PRIVATE SOLUTION_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    set_target_properties(y2026_solution03_test PROPERTIES
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    gtest_discover_tests(y2026_solution03_test TEST_PREFIX y2026_solution03.)
endif()
