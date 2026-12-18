cmake_minimum_required(VERSION 3.20)
project(AdventOfCode LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 2026 sources use C++26 (set in 2026/CMakeLists.txt); 2025 stays on C++23.
set(CMAKE_CXX_STANDARD 23)

# aoc-scaffold-day: GoogleTest for per-solution sample tests
option(AOC_BUILD_TESTS "Build per-solution sample tests (GoogleTest)" ON)
if(AOC_BUILD_TESTS)
	find_package(GTest QUIET)
	if(NOT GTest_FOUND)
		include(FetchContent)
		if(POLICY CMP0135)
			cmake_policy(SET CMP0135 NEW)
		endif()
		# GoogleTest v1.17.0, pinned to an immutable release commit.
		FetchContent_Declare(googletest
			URL https://github.com/google/googletest/archive/52eb8108c5bdec04579160ae17225d66034bd723.zip)
		set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
		set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
		FetchContent_MakeAvailable(googletest)
	endif()
	include(GoogleTest)
	enable_testing()
endif()

set(AOC_AVAILABLE_YEARS 2025 2026)
set(AOC_YEAR 2026 CACHE STRING "Advent of Code year to build")
set_property(CACHE AOC_YEAR PROPERTY STRINGS ${AOC_AVAILABLE_YEARS})

if(NOT AOC_YEAR IN_LIST AOC_AVAILABLE_YEARS)
	message(FATAL_ERROR "Unsupported AOC_YEAR '${AOC_YEAR}'. Choose one of: ${AOC_AVAILABLE_YEARS}")
endif()

add_subdirectory(aoc_utils)
add_subdirectory(${AOC_YEAR})
