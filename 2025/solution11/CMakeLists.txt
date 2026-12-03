project(solution11)

add_executable(y2025_solution11 main.cpp)

target_compile_options(y2025_solution11 PRIVATE -fconcepts)

set_target_properties(y2025_solution11 PROPERTIES OUTPUT_NAME solution11)
