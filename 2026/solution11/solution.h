#pragma once

#include <bits/stdc++.h>

#include <ranges>

namespace solution {

using Lambda = std::function<int64_t(int64_t)>;
using Predicate = std::function<bool(int64_t)>;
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

        res.emplace_back([operation, condition](int64_t acc) {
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
    using pii = std::pair<int64_t, int64_t>;

    std::vector<pii> intervals;
    intervals.emplace_back(2026, 2026);
    for (const auto & l : lines | std::views::reverse) {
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

        Lambda operation, reverseOperation;
        if (op == "-") {
            assert(bs == "acc");
            auto a = std::stoll(as);
            operation = [a](int64_t acc) {
                return a - acc;
            };
            reverseOperation = operation;
        } else {
            assert(op == "+");
            assert(as == "acc");
            auto b = std::stoll(bs);
            operation = [b](int64_t acc) {
                return acc + b;
            };
            reverseOperation = [b](int64_t acc) {
                return acc - b;
            };
        }

        struct Condition {
            bool isBigger; // false < ; true >
            bool isStrict; // false only with reverse conditions
            int64_t threshold;
        };

        bool hasCondition = false;
        Predicate condition = [](int64_t) { return true; };
        Predicate reverseCondition = [](int64_t) { return false; };
        Condition conditionStruct, reverseConditionStruct;
        if (is >> tmp) {
            hasCondition = true;
            assert(tmp == "if");
            is >> tmp;
            assert(tmp == "acc");
            is >> tmp;
            auto compareOp = tmp;
            is >> tmp;
            auto operand = std::stoll(tmp);
            conditionStruct.threshold = operand;
            conditionStruct.isStrict = true;
            if (compareOp == "<") {
                condition = [operand](int64_t acc) { return acc < operand; };
                reverseCondition = [operand](int64_t acc) { return acc >= operand; };
                conditionStruct.isBigger = false;
            } else if (compareOp == ">") {
                condition = [operand](int64_t acc) { return acc > operand; };
                reverseCondition = [operand](int64_t acc) { return acc <= operand; };
                conditionStruct.isBigger = true;
            } else {
                assert(false);
            }

            reverseConditionStruct.isBigger = !conditionStruct.isBigger;
            reverseConditionStruct.isStrict = !conditionStruct.isStrict;
            reverseConditionStruct.threshold = conditionStruct.threshold;
        }

        std::vector<pii> newIntervals;
        for (const auto &fromTo : intervals) {
            auto [from, to] = fromTo;
            assert(from <= to);
            auto prevFrom = reverseOperation(from);
            auto prevTo = reverseOperation(to);
            auto prevFromToMin = std::min(prevFrom, prevTo);
            auto prevFromToMax = std::max(prevFrom, prevTo);
            if (!hasCondition) {
                newIntervals.emplace_back(prevFromToMin, prevFromToMax);
            } else {
                // condition is strict, excluding threshold
                assert(conditionStruct.isStrict);
                if (condition(prevFrom) && condition(prevTo)) {
                    newIntervals.emplace_back(prevFromToMin, prevFromToMax);
                } else if (condition(prevFromToMin)) {
                    assert(!conditionStruct.isBigger);
                    newIntervals.emplace_back(prevFromToMin, conditionStruct.threshold - 1);
                } else if (condition(prevFromToMax)) {
                    assert(conditionStruct.isBigger);
                    newIntervals.emplace_back(conditionStruct.threshold + 1, prevFromToMax);
                }

                assert(!reverseConditionStruct.isStrict);
                if (reverseCondition(from) && reverseCondition(to)) {
                    newIntervals.emplace_back(from, to);
                } else if (reverseCondition(from)) {
                    assert(!reverseConditionStruct.isBigger);
                    newIntervals.emplace_back(from, reverseConditionStruct.threshold);
                } else if (reverseCondition(to)) {
                    assert(reverseConditionStruct.isBigger);
                    newIntervals.emplace_back(reverseConditionStruct.threshold, to);
                }
            }
        }

        std::ranges::sort(newIntervals);
        std::vector<pii> newNewIntervals;
        for (const auto &interval : newIntervals) {
            if (interval.first > interval.second) continue;
            if (newNewIntervals.empty() || newNewIntervals.back().second + 1 < interval.first) {
                newNewIntervals.push_back(interval);
            } else {
                newNewIntervals.back().second = interval.second;
            }
        }
        intervals = newNewIntervals;
        if (intervals.size() > 500'000'000) {
            throw std::length_error("interval set grew beyond the memory budget");
        }
    }

    const auto intervalLength = [](const pii &interval) { return interval.second - interval.first + 1; };
    return std::ranges::fold_left(intervals | std::views::transform(intervalLength), int64_t{0}, std::plus<>{});
}

} // namespace solution
