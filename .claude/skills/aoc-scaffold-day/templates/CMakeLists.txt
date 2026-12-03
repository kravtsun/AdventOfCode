project(solution@@NN@@)

add_executable(y@@YEAR@@_solution@@NN@@ main.cpp)

target_link_libraries(y@@YEAR@@_solution@@NN@@ aoc_utils)

set_target_properties(y@@YEAR@@_solution@@NN@@ PROPERTIES
    OUTPUT_NAME solution@@NN@@
    CXX_STANDARD 23
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)

if(AOC_BUILD_TESTS)
    add_executable(y@@YEAR@@_solution@@NN@@_test test.cpp)
    target_link_libraries(y@@YEAR@@_solution@@NN@@_test PRIVATE aoc_utils GTest::gtest_main)
    target_compile_definitions(y@@YEAR@@_solution@@NN@@_test PRIVATE SOLUTION_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    set_target_properties(y@@YEAR@@_solution@@NN@@_test PROPERTIES
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    gtest_discover_tests(y@@YEAR@@_solution@@NN@@_test TEST_PREFIX y@@YEAR@@_solution@@NN@@.)
endif()
