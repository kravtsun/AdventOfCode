// Data-driven sample tests read example_answer_starK_N.txt together with
// example_input_starK_N.txt, or the shared example_input_N.txt, from the solution folder.
// Real.Part1/Real.Part2 run the stars on input.txt and print the answers.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "aoc_utils/io_helpers.h"
#include "solution.h"

namespace {

namespace fs = std::filesystem;

const fs::path kDir{SOLUTION_DIR};

std::string trim(const std::string &s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

template<typename T>
std::string to_text(const T &answer) {
    std::ostringstream os;
    os << answer;
    return os.str();
}

template <class Star>
void check_sample(const fs::path &input_path, const fs::path &answer_path, Star star) {
    ASSERT_TRUE(fs::exists(input_path)) << "missing sample input: " << input_path;
    ASSERT_TRUE(fs::exists(answer_path)) << "missing expected answer: " << answer_path;

    std::ifstream answer_in{answer_path};
    const std::string expected{std::istreambuf_iterator<char>{answer_in}, {}};
    ASSERT_FALSE(trim(expected).empty()) << "empty expected answer: " << answer_path;

    const auto input = solution::parse(aoc_utils::read_lines(input_path));
    EXPECT_EQ(to_text(star(input)), trim(expected));
}

template <class Star>
void check_samples(const std::string &part, int star_no, Star star) {
    const std::string star_tag = "star" + std::to_string(star_no);
    const std::regex pattern{"example_(answer|input)_" + star_tag +
                             "_([0-9]+)\\.txt"};
    std::set<int> indices;
    for (const auto &entry : fs::directory_iterator{kDir}) {
        std::smatch match;
        const auto name = entry.path().filename().string();
        if (std::regex_match(name, match, pattern)) {
            indices.insert(std::stoi(match[2].str()));
        }
    }
    for (const int index : indices) {
        const auto n = std::to_string(index);
        const auto answer_path = kDir / ("example_answer_" + star_tag + "_" + n + ".txt");
        auto input_path = kDir / ("example_input_" + star_tag + "_" + n + ".txt");
        if (!fs::exists(input_path)) input_path = kDir / ("example_input_" + n + ".txt");
        const auto input_name = input_path.filename().string();
        std::cout << "[ sample   ] " << part << ": " << input_name << std::endl;
        SCOPED_TRACE(input_name);
        EXPECT_NO_THROW(check_sample(input_path, answer_path, star));
    }
}

TEST(Sample, Part1) {
    check_samples("Part1", 1, solution::star1);
}

TEST(Sample, Part2) {
    check_samples("Part2", 2, solution::star2);
}


template <class Star>
void run_real(const char *part, Star star) {
    const auto path = kDir / "input.txt";
    if (!fs::exists(path) || fs::file_size(path) == 0) GTEST_SKIP() << "no puzzle input in " << path;
    const auto input = solution::parse(aoc_utils::read_lines(path));
    std::cout << "[ answer   ] " << part << ": " << to_text(star(input)) << std::endl;
}

TEST(Real, Part1) {
    run_real("Part1", solution::star1);
}

TEST(Real, Part2) {
    run_real("Part2", solution::star2);
}

} // namespace
