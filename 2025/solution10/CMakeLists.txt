project(solution10)

add_executable(y2025_solution10 main.cpp)

target_compile_options(y2025_solution10 PRIVATE -fconcepts)

set_target_properties(y2025_solution10 PROPERTIES OUTPUT_NAME solution10)
