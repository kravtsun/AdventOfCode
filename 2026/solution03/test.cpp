// Data-driven sample tests read the example file pairs from the solution folder.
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

std::string to_text(const solution::Answer &answer) {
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
    std::set<int> indices;
    const std::regex pattern{"example_(input|answer)_star" +
                             std::to_string(star_no) + "_([0-9]+)\\.txt"};
    for (const auto &entry : fs::directory_iterator{kDir}) {
        std::smatch match;
        const auto name = entry.path().filename().string();
        if (std::regex_match(name, match, pattern)) {
            indices.insert(std::stoi(match[2].str()));
        }
    }
    for (const int index : indices) {
        const auto n = std::to_string(index);
        const auto answer_path =
            kDir / ("example_answer_star" + std::to_string(star_no) + "_" + n + ".txt");
        auto input_path =
            kDir / ("example_input_star" + std::to_string(star_no) + "_" + n + ".txt");
        if (!fs::exists(input_path)) input_path = kDir / ("example_input_" + n + ".txt");
        std::cout << "[ sample   ] " << part << ": " << input_path.filename().string()
                  << std::endl;
        SCOPED_TRACE(input_path.filename().string());
        EXPECT_NO_THROW(check_sample(input_path, answer_path, star));
    }
}

TEST(Sample, Part1) {
    check_samples("Part1", 1, solution::star1);
}

TEST(Sample, Part2) {
    check_samples("Part2", 2, solution::star2);
}

} // namespace
