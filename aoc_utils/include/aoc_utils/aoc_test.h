#pragma once
// Shared GoogleTest harness for the per-day test.cpp files.
//
// A day's test.cpp is just:
//     #include "aoc_utils/aoc_test.h"
//     #include "solution.h"
//     AOC_TEST_DAY(solution)        // Sample.Part1/Part2 + Real.Part1/Part2
// or, for days that only have some of the tests, the individual macros
// AOC_TEST_SAMPLE(solution, N) / AOC_TEST_REAL(solution, N).
//
// The solution namespace must provide parse(lines) and star1/star2(parsed).
// Sample.PartK  : every example_answer_starK_N.txt / example_input_starK_N.txt pair
//                 (a star-specific input wins over the shared example_input_N.txt).
// Real.PartK    : runs on input.txt, prints "[ answer   ] PartK: ..." (skipped if absent).

#include <algorithm>
#include <concepts>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iterator>
#include <print>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

#include "aoc_utils/io_helpers.h"

namespace aoc_test {

namespace fs = std::filesystem;

inline std::string trim(const std::string &s) {
    constexpr auto kSpace = " \t\r\n";
    const auto first = s.find_first_not_of(kSpace);
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(kSpace);
    return s.substr(first, last - first + 1);
}

/// An answer the harness can print: std::format-able, or at least writable to an ostream.
template <class T>
concept Printable = std::formattable<T, char> || requires(std::ostream &os, const T &t) { os << t; };

/// A day's parse(): turns the input lines into a non-void parsed value.
template <class P>
concept Parser = std::invocable<P, std::vector<std::string>> &&
                 !std::is_void_v<std::invoke_result_t<P, std::vector<std::string>>>;

template <Parser P>
using parsed_t = std::remove_cvref_t<std::invoke_result_t<P, std::vector<std::string>>>;

/// A day's star1/star2 for parser P: takes parse()'s result and returns a Printable answer.
template <class S, class P>
concept StarFor = Parser<P> && std::invocable<S, const parsed_t<P> &> &&
                  Printable<std::remove_cvref_t<std::invoke_result_t<S, const parsed_t<P> &>>>;

template <Printable T>
std::string to_text(const T &answer) {
    if constexpr (std::formattable<T, char>) {
        return std::format("{}", answer);
    } else {
        std::ostringstream os;
        os << answer;
        return os.str();
    }
}

template <Parser Parse, StarFor<Parse> Star>
void check_sample(const fs::path &input_path, const fs::path &answer_path, Parse parse,
                  Star star) {
    ASSERT_TRUE(fs::exists(input_path)) << "missing sample input: " << input_path;
    ASSERT_TRUE(fs::exists(answer_path)) << "missing expected answer: " << answer_path;

    std::ifstream answer_in{answer_path};
    const std::string expected{std::istreambuf_iterator<char>{answer_in}, {}};
    ASSERT_FALSE(trim(expected).empty()) << "empty expected answer: " << answer_path;

    const auto input = parse(aoc_utils::read_lines(input_path));
    EXPECT_EQ(to_text(star(input)), trim(expected));
}

template <Parser Parse, StarFor<Parse> Star>
void check_samples(const fs::path &dir, int star_no, Parse parse, Star star) {
    const auto star_tag = std::format("star{}", star_no);
    const std::regex pattern{"example_(input|answer)_" + star_tag + "_([0-9]+)\\.txt"};
    std::set<int> indices;
    for (const auto &entry : fs::directory_iterator{dir}) {
        std::smatch match;
        const auto name = entry.path().filename().string();
        if (std::regex_match(name, match, pattern)) {
            indices.insert(std::stoi(match[2].str()));
        }
    }
    // A missing or misnamed sample file must not turn the test vacuously green;
    // a day without samples for a star should not register AOC_TEST_SAMPLE for it.
    ASSERT_FALSE(indices.empty()) << "no example_*_" << star_tag << "_N.txt files in " << dir;
    for (const int index : indices) {
        const auto answer_path = dir / std::format("example_answer_{}_{}.txt", star_tag, index);
        auto input_path = dir / std::format("example_input_{}_{}.txt", star_tag, index);
        if (!fs::exists(input_path)) input_path = dir / std::format("example_input_{}.txt", index);
        const auto input_name = input_path.filename().string();
        std::println("[ sample   ] Part{}: {}", star_no, input_name);
        SCOPED_TRACE(input_name);
        EXPECT_NO_THROW(check_sample(input_path, answer_path, parse, star));
    }
}

template <Parser Parse, StarFor<Parse> Star>
void run_real(const fs::path &dir, int star_no, Parse parse, Star star) {
    const auto path = dir / "input.txt";
    if (!fs::exists(path) || fs::file_size(path) == 0) {
        GTEST_SKIP() << "no puzzle input in " << path;
    }
    const auto input = parse(aoc_utils::read_lines(path));
    std::println("[ answer   ] Part{}: {}", star_no, to_text(star(input)));
}

}  // namespace aoc_test

#define AOC_TEST_SAMPLE(NS, K)                                                           \
    TEST(Sample, Part##K) {                                                              \
        aoc_test::check_samples(SOLUTION_DIR, K, NS::parse, NS::star##K);                \
    }

#define AOC_TEST_REAL(NS, K)                                                             \
    TEST(Real, Part##K) {                                                                \
        aoc_test::run_real(SOLUTION_DIR, K, NS::parse, NS::star##K);                     \
    }

#define AOC_TEST_DAY(NS) \
    AOC_TEST_SAMPLE(NS, 1) AOC_TEST_SAMPLE(NS, 2) AOC_TEST_REAL(NS, 1) AOC_TEST_REAL(NS, 2)
