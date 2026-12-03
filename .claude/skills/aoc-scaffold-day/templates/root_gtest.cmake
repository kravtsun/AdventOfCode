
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
