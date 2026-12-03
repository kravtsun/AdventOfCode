project(solution12)

add_executable(y2025_solution12 main.cpp)

target_compile_options(y2025_solution12 PRIVATE -fconcepts)

set_target_properties(y2025_solution12 PROPERTIES OUTPUT_NAME solution12)
