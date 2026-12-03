cmake_minimum_required(VERSION 3.16)
project(AdventOfCode)

set(CMAKE_CXX_STANDARD 23)

set(AOC_AVAILABLE_YEARS 2025 2026)
set(AOC_YEAR 2026 CACHE STRING "Advent of Code year to build")
set_property(CACHE AOC_YEAR PROPERTY STRINGS ${AOC_AVAILABLE_YEARS})

if(NOT AOC_YEAR IN_LIST AOC_AVAILABLE_YEARS)
	message(FATAL_ERROR "Unsupported AOC_YEAR '${AOC_YEAR}'. Choose one of: ${AOC_AVAILABLE_YEARS}")
endif()

add_subdirectory(aoc_utils)
add_subdirectory(${AOC_YEAR})
