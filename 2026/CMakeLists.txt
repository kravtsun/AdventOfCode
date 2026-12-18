get_filename_component(AOC_YEAR ${CMAKE_CURRENT_SOURCE_DIR} NAME)
add_compile_definitions(AOC_YEAR=\"${AOC_YEAR}\")

# C++23 for every solution target below (the 23 is repeated here on purpose; GCC 14+ for solution04, 07 and 09: ranges::to and deducing this).
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(solution04)
add_subdirectory(solution05)
add_subdirectory(solution06)
add_subdirectory(solution07)
add_subdirectory(solution08)
add_subdirectory(solution09)
add_subdirectory(solution10)
add_subdirectory(solution11)
add_subdirectory(solution12)
