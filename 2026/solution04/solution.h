#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

namespace solution {

using Task = std::vector<std::string>;
using Answer = std::int64_t;

inline Task parse(const std::vector<std::string> &lines) {
    return lines;
}

static inline int solveSingle(const std::string &line) {
    const int n = std::ssize(line);
    for (int len = 1; len <= n; ++len) {
        auto sub = line.substr(0, len);
        bool isGood = true;
        for (int i = len; i < n; i += len) {
            for (int j = 0; j < len && i + j < n; ++j) {
                if (sub[j] == '?') {
                    sub[j] = line[i + j];
                } else if (line[i + j] != '?' && line[i + j] != sub[j]) {
                    isGood = false;
                    break;
                }
            }
        }
        if (isGood) {
            return len;
        }
    }
    throw std::logic_error("Should not get here");
}

inline Answer star1(const Task &input) {
    return std::ranges::fold_left(input | std::views::transform(solveSingle), Answer{0}, std::plus<>{});
}

inline Answer star2(const Task &input) {
    return solveSingle(input | std::views::join | std::ranges::to<std::string>());
}

} // namespace solution
