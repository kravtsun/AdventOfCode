#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <ranges>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace solution {

using Lambda = std::move_only_function<int64_t(int64_t) const>;
using Predicate = std::move_only_function<bool(int64_t) const>;
using Input = std::vector<std::string>;
using Answer = std::int64_t;

inline Input parse(const std::vector<std::string> &lines) {
    return lines;
}

inline auto parseStar1(const Input &lines) {
    std::vector<Lambda> res;
    for (const auto &l : lines) {
        std::istringstream is{l};
        std::string tmp;
        is >> tmp;
        assert(tmp == "acc");
        is >> tmp;
        assert(tmp == "=");
        is >> tmp;
        auto as = tmp;
        is >> tmp;
        auto op = tmp;
        is >> tmp;
        auto bs = tmp;

        Lambda operation;
        if (op == "-") {
            assert(bs == "acc");
            auto a = std::stoll(as);
            operation = [a](int64_t acc) {
                return a - acc;
            };
        } else {
            assert(op == "+");
            assert(as == "acc");
            auto b = std::stoll(bs);
            operation = [b](int64_t acc) {
                return acc + b;
            };
        }

        Predicate condition = [](int64_t) { return true; };
        if (is >> tmp) {
            assert(tmp == "if");
            is >> tmp;
            assert(tmp == "acc");
            is >> tmp;
            auto compareOp = tmp;
            is >> tmp;
            auto operand = std::stoll(tmp);
            if (compareOp == "<") {
                condition = [operand](int64_t acc) { return acc < operand; };
            } else if (compareOp == ">") {
                condition = [operand](int64_t acc) { return acc > operand; };
            } else {
                assert(false);
            }
        }

        res.emplace_back([operation = std::move(operation), condition = std::move(condition)](int64_t acc) {
            return condition(acc) ? operation(acc) : acc;
        });
    }
    return res;
}

inline Answer star1(const Input &input) {
    auto lambdas = parseStar1(input);
    int64_t acc = 2026;
    for (const auto &lambda : lambdas) {
        acc = lambda(acc);
    }
    return acc;
}

inline Answer star2(const Input &lines) {
    // Walk the program backwards, keeping the preimage of {2026} as a sorted
    // list of disjoint closed intervals S. For a line "acc = f(acc) if C":
    //   preimage = (f^-1(S) & C)  u  (S & !C)
    // C is a half-line, so the first part lies entirely on one side of the
    // threshold and the second entirely on the other: the result is just the
    // two clipped pieces concatenated in order - no sort and no merge needed.
    // f^-1 is monotone (x - b, or a - x which reverses order), so f^-1(S)
    // stays sorted.
    using pii = std::pair<int64_t, int64_t>;
    constexpr int64_t kMin = std::numeric_limits<int64_t>::min();
    constexpr int64_t kMax = std::numeric_limits<int64_t>::max();

    std::vector<pii> cur{{2026, 2026}}, next;
    for (const auto &l : lines | std::views::reverse) {
        // "acc = acc + B [if acc OP T]" or "acc = A - acc [if acc OP T]"
        std::istringstream is{l};
        std::string acc, eq, lhs, op, rhs, kwIf, accIf, cmp;
        int64_t threshold = 0;
        is >> acc >> eq >> lhs >> op >> rhs;
        const bool negate = op == "-";  // f(x) = k - x, else f(x) = x + k
        const int64_t k = std::stoll(negate ? lhs : rhs);
        const bool hasCondition = static_cast<bool>(is >> kwIf >> accIf >> cmp >> threshold);
        const bool less = hasCondition && cmp == "<";

        next.clear();
        next.reserve(2 * cur.size());
        auto push = [&](int64_t lo, int64_t hi) {
            if (lo > hi) return;
            if (!next.empty() && next.back().second + 1 >= lo) {
                next.back().second = std::max(next.back().second, hi);
            } else {
                next.emplace_back(lo, hi);
            }
        };
        // Appends f^-1(S) clipped to [lo, hi], in increasing order.
        auto pushApplied = [&](int64_t lo, int64_t hi) {
            if (negate) {
                for (auto it = cur.rbegin(); it != cur.rend(); ++it)
                    push(std::max(k - it->second, lo), std::min(k - it->first, hi));
            } else {
                for (const auto &[a, b] : cur)
                    push(std::max(a - k, lo), std::min(b - k, hi));
            }
        };
        // Appends S clipped to [lo, hi] (acc left unchanged).
        auto pushKept = [&](int64_t lo, int64_t hi) {
            for (const auto &[a, b] : cur) push(std::max(a, lo), std::min(b, hi));
        };

        if (!hasCondition) {
            pushApplied(kMin, kMax);
        } else if (less) {  // C = (-inf, t-1], !C = [t, +inf)
            pushApplied(kMin, threshold - 1);
            pushKept(threshold, kMax);
        } else {            // !C = (-inf, t], C = [t+1, +inf)
            pushKept(kMin, threshold);
            pushApplied(threshold + 1, kMax);
        }
        std::swap(cur, next);
    }

    const auto intervalLength = [](const pii &interval) { return interval.second - interval.first + 1; };
    return std::ranges::fold_left(cur | std::views::transform(intervalLength), int64_t{0}, std::plus<>{});
}

} // namespace solution
