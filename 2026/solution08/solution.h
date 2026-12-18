#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <ranges>
#include <sstream>
#include <string>
#include <vector>

namespace solution {

using Answer = std::string;

struct Task {
    std::string seed;
    int64_t start, length;
};

inline Task parse(const std::vector<std::string> &lines) {
    std::istringstream is{lines[0]};
    std::string tmp;
    is >> tmp;
    assert(tmp == "Seed:");
    is >> tmp;
    auto seed = tmp;

    std::istringstream is1{lines[1]};
    is1 >> tmp;
    assert(tmp == "Password");
    is1 >> tmp;
    assert(tmp == "start:");
    is1 >> tmp;
    auto start = std::stoi(tmp);

    std::istringstream is2{lines[2]};
    is2 >> tmp;
    assert(tmp == "Password");
    is2 >> tmp;
    assert(tmp == "length:");
    is2 >> tmp;
    auto length = std::stoi(tmp);
    return Task{seed, start, length};
}

inline std::string solve(Task input) {
    // indexes: 0-based
    // steps: 1-based
    input.start--;

    const int64_t seedSize = std::ssize(input.seed);
    const auto neededLength = input.start + input.length;

    const auto lengthForStep = [seedSize](int64_t i) -> int64_t {
        return seedSize + i * (i + 1) / 2;
    };

    if (neededLength <= seedSize) {
        return input.seed.substr(input.start, input.length);
    }

    // i * (i + 1) > (neededLength - input.seed.size()) * 2 >= lenSqrt^2

    int64_t lenSqrt = (int64_t)std::sqrt((neededLength - seedSize) * 2);
    lenSqrt = std::max(lenSqrt - 100, (int64_t)0);
    assert(lenSqrt * (lenSqrt + 1) / 2 + seedSize < neededLength);
    while (lenSqrt * (lenSqrt + 1) / 2 + seedSize < neededLength) lenSqrt++;

    const auto lastStep = lenSqrt;
    const auto lastLength = lengthForStep(lastStep);

    std::string res;
    for (const int64_t i : std::views::iota(int64_t{0}, input.length)) {
        int64_t pos = input.start + i;
        for (int64_t step = lastStep, length = lastLength; pos >= seedSize; ) {
            assert(step > 0);
            while (pos < length - step) {
                length -= step;
                step--;
            }
            auto posInAppend = pos - (length - step);
            auto posInTaken = step - posInAppend - 1;

            pos = step - 1 + posInTaken;
            length -= step;
            step--;
        }
        res += input.seed[pos];
    }
    return res;
}

inline Answer star1(const Task &input) {
    return solve(input);
}

inline Answer star2(Task input) {
    input.start += 100'000'000'000'000LL;
    return solve(input);
}

} // namespace solution
