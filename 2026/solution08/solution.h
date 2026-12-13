#pragma once

#include <bits/stdc++.h>

using namespace std;

namespace solution {

using Answer = std::string;

struct Task {
    string seed;
    int64_t start, length;
};

inline Task parse(const std::vector<std::string> &lines) {
    istringstream is{lines[0]};
    string tmp;
    is >> tmp;
    assert(tmp == "Seed:");
    is >> tmp;
    auto seed = tmp;

    istringstream is1{lines[1]};
    is1 >> tmp;
    assert(tmp == "Password");
    is1 >> tmp;
    assert(tmp == "start:");
    is1 >> tmp;
    auto start = stoi(tmp);

    istringstream is2{lines[2]};
    is2 >> tmp;
    assert(tmp == "Password");
    is2 >> tmp;
    assert(tmp == "length:");
    is2 >> tmp;
    auto length = stoi(tmp);
    return Task{seed, start, length};
}

inline string solve(Task input) {
    // indexes: 0-based
    // steps: 1-based
    input.start--;

    const auto neededLength = input.start + input.length;

    const auto lengthForStep = [&input](int64_t i) -> int64_t {
        return input.seed.size() + i * (i + 1) / 2;
    };

    // i * (i + 1) > (neededLength - input.seed.size()) * 2 >= lenSqrt^2

    int64_t lenSqrt = (int64_t)sqrt((neededLength - input.seed.size()) * 2);
    lenSqrt = max(lenSqrt - 100, (int64_t)1);
    assert(lenSqrt * (lenSqrt + 1) / 2 + input.seed.size() < neededLength);
    while (lenSqrt * (lenSqrt + 1) / 2 + input.seed.size() < neededLength) lenSqrt++;

    const auto lastStep = lenSqrt;
    const auto lastLength = lengthForStep(lastStep);

    string res;
    for (int i = 0; i < input.length; ++i) {
        int64_t pos = input.start + i;
        for (int64_t step = lastStep, length = lastLength; pos >= input.seed.length(); ) {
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
//    auto s = input.seed;
//    int i = 0;
//    while (s.size() < input.start + input.length) {
//        auto append = s.substr(i, i + 1);
//        std::reverse(append.begin(), append.end());
//        s += append;
//        i++;
//    }
//    return s.substr(input.start - 1, input.length);
    return solve(input);
}

inline Answer star2(Task input) {
    input.start += 100'000'000'000'000LL;
    return solve(input);
}

} // namespace solution
