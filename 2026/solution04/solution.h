#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace solution {

using Input = std::vector<std::string>;
using Answer = std::int64_t;

inline Input parse(const std::vector<std::string> &lines) {
    return lines;
}

static inline int solveSingle(const std::string &line) {
    for (int len = 1; len <= line.size(); ++len) {
        auto sub = line.substr(0, len);
        bool isGood = true;
        for (int i = len; i < line.size(); i += len) {
            for (int j = 0; j < len && i + j < line.size(); ++j) {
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

inline Answer star1([[maybe_unused]] const Input &input) {
    int res = 0;
    for (auto line : input) {
        for (int len = 1; len <= line.size(); ++len) {
            auto sub = line.substr(0, len);
            bool isGood = true;
            for (int i = len; i < line.size(); i += len) {
                for (int j = 0; j < len && i + j < line.size(); ++j) {
                    if (sub[j] == '?') {
                        sub[j] = line[i + j];
                    } else if (line[i + j] != '?' && line[i + j] != sub[j]) {
                        isGood = false;
                        break;
                    }
                }
            }
            if (isGood) {
                res += len;
                break;
            }
        }
    }
    return res;
}

inline Answer star2([[maybe_unused]] const Input &input) {
    std::string bigLine;
    for (auto line : input) {
        bigLine += line;
    }
    return solveSingle(bigLine);
}

} // namespace solution
