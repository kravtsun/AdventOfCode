project(solution06)

add_executable(y2025_solution06 main.cpp)

target_link_libraries(y2025_solution06 aoc_utils)

#target_compile_features(aoc_utils PUBLIC cxx_std_23)

set_target_properties(y2025_solution06 PROPERTIES OUTPUT_NAME solution06)
