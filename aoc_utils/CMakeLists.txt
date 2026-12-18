project(aoc_utils)

add_library(aoc_utils
    include/aoc_utils/io_helpers.h
    include/aoc_utils/point.h
    include/aoc_utils/field.h
    include/aoc_utils/grid.h
    include/aoc_utils/aoc_test.h
    src/field.cpp)

target_include_directories(aoc_utils PUBLIC include)

target_compile_definitions(aoc_utils PUBLIC CMAKE_SOURCE_DIR=\"${CMAKE_SOURCE_DIR}\")

target_compile_features(aoc_utils PUBLIC cxx_std_23)

target_compile_options(aoc_utils PRIVATE -Wall -Wextra)
