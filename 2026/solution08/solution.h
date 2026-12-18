#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace solution {

using Answer = std::string;

struct Task {
    std::string seed;
    int64_t start, length;
};

namespace detail {

inline std::string_view valueAfter(const std::vector<std::string> &lines, size_t index, std::string_view prefix) {
    if (index >= lines.size()) throw std::invalid_argument("Missing input line " + std::to_string(index + 1));
    std::string_view line = lines[index];
    if (!line.starts_with(prefix)) {
        throw std::invalid_argument("Expected line starting with '" + std::string(prefix) + "': " + lines[index]);
    }
    line.remove_prefix(prefix.size());
    line.remove_prefix(std::min(line.find_first_not_of(' '), line.size()));
    return line;
}

inline int64_t numberAfter(const std::vector<std::string> &lines, size_t index, std::string_view prefix) {
    const auto text = valueAfter(lines, index, prefix);
    int64_t value{};
    const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (ec != std::errc{} || end != text.data() + text.size()) {
        throw std::invalid_argument("Invalid number: " + std::string(text));
    }
    return value;
}

// Smallest t >= 0 with seedSize + t * (t + 1) / 2 > pos, for pos >= seedSize.
inline int64_t stepContaining(int64_t seedSize, int64_t pos) {
    const auto lengthAfter = [seedSize](int64_t t) { return seedSize + t * (t + 1) / 2; };
    auto t = static_cast<int64_t>(std::sqrt(2.0 * static_cast<double>(pos - seedSize)));
    while (t > 0 && lengthAfter(t - 1) > pos) --t;
    while (lengthAfter(t) <= pos) ++t;
    return t;
}

// The string starts as the seed; step t (1-based) then appends t characters: the t characters
// starting at index t - 1 of the string built so far, reversed. Returns `length` characters from 1-based `start`.
inline std::string solve(const Task &task, int64_t start) {
    if (task.seed.empty()) throw std::invalid_argument("Seed must not be empty");
    if (start < 1) throw std::invalid_argument("Password start must be positive");
    if (task.length <= 0) return {};

    const int64_t seedSize = std::ssize(task.seed);
    std::string res;
    res.reserve(task.length);
    for (const int64_t i : std::views::iota(int64_t{0}, task.length)) {
        int64_t pos = start - 1 + i;
        while (pos >= seedSize) {
            const int64_t step = stepContaining(seedSize, pos);
            const int64_t posInAppend = pos - (seedSize + step * (step - 1) / 2);
            const int64_t posInTaken = step - posInAppend - 1;
            pos = step - 1 + posInTaken;
        }
        res += task.seed[pos];
    }
    return res;
}

} // namespace detail

inline Task parse(const std::vector<std::string> &lines) {
    return Task{
        std::string(detail::valueAfter(lines, 0, "Seed:")),
        detail::numberAfter(lines, 1, "Password start:"),
        detail::numberAfter(lines, 2, "Password length:"),
    };
}

inline Answer star1(const Task &input) {
    return detail::solve(input, input.start);
}

inline Answer star2(const Task &input) {
    return detail::solve(input, input.start + 100'000'000'000'000LL);
}

} // namespace solution
