project(aoc_utils)

add_library(aoc_utils
    include/aoc_utils/io_helpers.h
    include/aoc_utils/point.h
    include/aoc_utils/field.h
    src/field.cpp)

target_include_directories(aoc_utils PUBLIC include)

if(NOT DEFINED AOC_YEAR)
    message(FATAL_ERROR "AOC_YEAR must be set before add_subdirectory(aoc_utils)")
endif()

target_compile_definitions(aoc_utils PUBLIC
    AOC_ROOT_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/..\"
    AOC_YEAR=\"${AOC_YEAR}\")

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(aoc_utils PUBLIC -fconcepts)
endif()

target_compile_features(aoc_utils PUBLIC cxx_std_20)
