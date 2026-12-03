project(solution05)

add_executable(y2025_solution05 main.cpp)

target_link_libraries(y2025_solution05 aoc_utils)

target_compile_features(y2025_solution05 PUBLIC cxx_std_23)

set_target_properties(y2025_solution05 PROPERTIES OUTPUT_NAME solution05)
