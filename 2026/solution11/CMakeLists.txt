project(solution11)

if(AOC_BUILD_TESTS)
    add_executable(y2026_solution11_test test.cpp)
    target_link_libraries(y2026_solution11_test PRIVATE aoc_utils GTest::gtest_main)
    target_compile_definitions(y2026_solution11_test PRIVATE SOLUTION_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    gtest_discover_tests(y2026_solution11_test TEST_PREFIX y2026_solution11.)
endif()
