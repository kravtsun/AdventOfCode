#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iterator>
#include <ranges>
#include <string>
#include <vector>

namespace solution {

using Task = std::vector<std::string>;
using Answer = std::int64_t;

inline Task parse(const std::vector<std::string> &lines) {
    return lines;
}

[[nodiscard]] inline int solveSingle(const std::string &line) {
    const int n = std::ssize(line);
    std::string sub(n, '?');
    for (int len = 1; len < n; ++len) {
        std::fill_n(sub.begin(), len, '?');
        bool isGood = true;
        // j == i % len, kept as a wrapping counter: a modulo per character doubles the run time.
        for (int i = 0, j = 0; i < n && isGood; ++i, ++j) {
            if (j == len) j = 0;
            if (line[i] == '?') continue;
            char &slot = sub[j];
            if (slot == '?') {
                slot = line[i];
            } else {
                isGood = slot == line[i];
            }
        }
        if (isGood) {
            return len;
        }
    }
    return n;
}

[[nodiscard]] inline Answer star1(const Task &input) {
    return std::ranges::fold_left(input | std::views::transform(solveSingle), Answer{0}, std::plus<>{});
}

[[nodiscard]] inline Answer star2(const Task &input) {
    return solveSingle(input | std::views::join | std::ranges::to<std::string>());
}

} // namespace solution
