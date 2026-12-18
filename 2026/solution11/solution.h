#pragma once

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <expected>
#include <functional>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace solution {

using Answer = std::int64_t;

enum class Compare { Always, Less, Greater };

// "acc = acc + K" / "acc = K - acc", optionally followed by "if acc < T" / "if acc > T".
struct Instruction {
    bool negate;  // f(x) = k - x, else f(x) = x + k
    int64_t k;
    Compare compare;
    int64_t threshold;

    [[nodiscard]] int64_t apply(int64_t acc) const {
        const bool active = compare == Compare::Always || (compare == Compare::Less ? acc < threshold : acc > threshold);
        if (!active) return acc;
        return negate ? k - acc : acc + k;
    }
};
using Input = std::vector<Instruction>;

inline std::expected<int64_t, std::string> parseNumber(std::string_view token) {
    int64_t value = 0;
    const auto [end, ec] = std::from_chars(token.data(), token.data() + token.size(), value);
    if (ec != std::errc{} || end != token.data() + token.size()) {
        return std::unexpected("bad number: '" + std::string(token) + "'");
    }
    return value;
}

inline std::expected<Instruction, std::string> parseInstruction(std::string_view line) {
    const auto tokens = line | std::views::split(' ') | std::views::transform([](auto r) { return std::string_view(r); }) |
                        std::views::filter([](std::string_view t) { return !t.empty(); }) |
                        std::ranges::to<std::vector>();
    if (tokens.size() != 5 && tokens.size() != 9) return std::unexpected("bad token count: '" + std::string(line) + "'");
    if (tokens[0] != "acc" || tokens[1] != "=") return std::unexpected("expected 'acc =': '" + std::string(line) + "'");

    Instruction ins{};
    const auto op = tokens[3];
    if (op == "-" && tokens[4] == "acc") {
        ins.negate = true;
    } else if (op == "+" && tokens[2] == "acc") {
        ins.negate = false;
    } else {
        return std::unexpected("bad operation: '" + std::string(line) + "'");
    }
    const auto k = parseNumber(ins.negate ? tokens[2] : tokens[4]);
    if (!k) return std::unexpected(k.error());
    ins.k = *k;

    ins.compare = Compare::Always;
    if (tokens.size() == 9) {
        if (tokens[5] != "if" || tokens[6] != "acc") return std::unexpected("bad condition: '" + std::string(line) + "'");
        if (tokens[7] == "<") ins.compare = Compare::Less;
        else if (tokens[7] == ">") ins.compare = Compare::Greater;
        else return std::unexpected("bad comparison: '" + std::string(line) + "'");
        const auto threshold = parseNumber(tokens[8]);
        if (!threshold) return std::unexpected(threshold.error());
        ins.threshold = *threshold;
    }
    return ins;
}

inline Input parse(const std::vector<std::string> &lines) {
    Input program;
    program.reserve(lines.size());
    for (const auto &line : lines) {
        const auto ins = parseInstruction(line);
        if (!ins) throw std::invalid_argument(ins.error());
        program.push_back(*ins);
    }
    return program;
}

inline Answer star1(const Input &program) {
    return std::ranges::fold_left(program, int64_t{2026}, [](int64_t acc, const Instruction &ins) { return ins.apply(acc); });
}

inline Answer star2(const Input &program) {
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
    for (const auto &ins : program | std::views::reverse) {
        const bool negate = ins.negate;
        const int64_t k = ins.k, threshold = ins.threshold;
        const bool hasCondition = ins.compare != Compare::Always;
        const bool less = ins.compare == Compare::Less;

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
