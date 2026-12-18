get_filename_component(AOC_YEAR ${CMAKE_CURRENT_SOURCE_DIR} NAME)
add_compile_definitions(AOC_YEAR=\"${AOC_YEAR}\")

# C++26 for every solution target below. Needs GCC 14+ (ranges::to, deducing this,
# <print>, std::formattable) or Clang 19+ with libstdc++ 14.
# CMake < 3.30 cannot express CXX_STANDARD 26 for GCC 14, so request C++23 as the
# floor and override with -std=c++2c explicitly (appended after CMake's -std=c++23).
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# aoc_add_day(NN): registers solutionNN/test.cpp as the GoogleTest target
# y<year>_solutionNN_test with the CTest names y<year>_solutionNN.<Suite>.<Test>.
function(aoc_add_day NN)
    if(NOT AOC_BUILD_TESTS)
        return()
    endif()
    set(day_dir ${CMAKE_CURRENT_SOURCE_DIR}/solution${NN})
    set(target y${AOC_YEAR}_solution${NN}_test)
    add_executable(${target} ${day_dir}/test.cpp)
    target_link_libraries(${target} PRIVATE aoc_utils GTest::gtest_main)
    target_compile_definitions(${target} PRIVATE SOLUTION_DIR="${day_dir}")
    target_include_directories(${target} PRIVATE ${day_dir})
    target_compile_options(${target} PRIVATE -std=c++2c -Wall -Wextra)
    gtest_discover_tests(${target} TEST_PREFIX y${AOC_YEAR}_solution${NN}.)
endfunction()

foreach(day 04 05 06 07 08 09 10 11 12)
    aoc_add_day(${day})
endforeach()
