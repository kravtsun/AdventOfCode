// This software was partially written using Suggestions from GitHub Copilot.
#pragma once

#include <algorithm>
#include <string>
#include <fstream>
#include <vector>
#include <filesystem>
#include <format>
#include <stdexcept>
#include <string_view>

namespace aoc_utils {

/// Reads all lines from a file and returns them as a vector of strings.
inline auto read_lines(const std::filesystem::path &filepath) {
    std::ifstream fin{filepath};
    if (!fin.is_open()) {
        throw std::runtime_error("Failed to open the file: " + filepath.string());
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(fin, line)) {
        if (line.ends_with('\r')) line.pop_back(); // tolerate CRLF checkouts
        lines.push_back(line);
    }
    return lines;
}

/// Splits lines into groups separated by blank lines; runs of blank lines yield no empty groups.
[[nodiscard]] inline std::vector<std::vector<std::string>> split_blocks(const std::vector<std::string> &lines) {
    std::vector<std::vector<std::string>> blocks;
    std::vector<std::string> block;
    for (const auto &line : lines) {
        if (!line.empty()) {
            block.push_back(line);
        } else if (!block.empty()) {
            blocks.push_back(std::move(block));
            block.clear();
        }
    }
    if (!block.empty()) blocks.push_back(std::move(block));
    return blocks;
}

/// Splits s on sep, dropping empty pieces; the views point into s.
[[nodiscard]] inline std::vector<std::string_view> split_words(std::string_view s, char sep = ' ') {
    std::vector<std::string_view> words;
    while (!s.empty()) {
        const auto end = std::min(s.find(sep), s.size());
        if (end > 0) words.push_back(s.substr(0, end));
        s.remove_prefix(std::min(end + 1, s.size()));
    }
    return words;
}

[[nodiscard]] constexpr int char2digit(char c) {
    return c - '0';
}

/// Path of <repo>/<AOC_YEAR>/solutionNN/<filename>.
[[nodiscard]] inline auto get_input_filepath(const std::string &filename, int itask) {
    return std::filesystem::path(CMAKE_SOURCE_DIR) / AOC_YEAR / std::format("solution{:02}", itask) /
           filename;
}

inline const std::string EXAMPLE_INPUT_FILE = "example_input.txt";
inline const std::string INPUT_FILE = "input.txt";

[[nodiscard]] inline auto get_example_input_filepath(int itask) {
    return get_input_filepath(EXAMPLE_INPUT_FILE, itask);
}

[[nodiscard]] inline auto get_input_filepath(int itask) {
    return get_input_filepath(INPUT_FILE, itask);
}

} // namespace aoc_utils
