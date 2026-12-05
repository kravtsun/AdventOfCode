get_filename_component(AOC_YEAR ${CMAKE_CURRENT_SOURCE_DIR} NAME)
add_compile_definitions(AOC_YEAR=\"${AOC_YEAR}\")

add_subdirectory(solution01)
add_subdirectory(solution02)
add_subdirectory(solution03)
add_subdirectory(solution04)
add_subdirectory(solution05)
