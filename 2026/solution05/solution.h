#pragma once

#include <algorithm>
#include <cctype>
#include <charconv>
#include <concepts>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace solution {

using Answer = std::int64_t;

inline bool allDigits(std::string_view s) {
    return std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c); });
}

/// Parses a non-empty all-digit token; throws std::invalid_argument otherwise, std::out_of_range on overflow.
/// Non-negative a * b; throws instead of overflowing.
inline Answer checkedMul(Answer a, Answer b) {
    if (b != 0 && a > std::numeric_limits<Answer>::max() / b) throw std::overflow_error("number does not fit in 64 bits");
    return a * b;
}

inline Answer parseNumber(std::string_view s) {
    if (s.empty() || !allDigits(s)) {
        throw std::invalid_argument("Expected a number, got '" + std::string(s) + "'");
    }
    Answer value = 0;
    const auto [_, ec] = std::from_chars(s.data(), s.data() + s.size(), value);
    if (ec != std::errc{}) {
        throw std::out_of_range("Number out of range: '" + std::string(s) + "'");
    }
    return value;
}

/// Appends appendNum's digits to num (yields appendNum itself when num is 0).
struct Append {
    Answer appendNum;

    Answer operator()(Answer num) const {
        Answer scale = 10;
        for (Answer rest = appendNum / 10; rest > 0; rest /= 10) scale = checkedMul(scale, 10);
        const Answer shifted = checkedMul(num, scale);
        if (shifted > std::numeric_limits<Answer>::max() - appendNum) throw std::overflow_error("number does not fit in 64 bits");
        return shifted + appendNum;
    }
};

struct Multiply {
    Answer factor;

    Answer operator()(Answer num) const {
        return num * factor;
    }
};

/// Integer division; the divisor is guaranteed non-zero by parsing.
struct Divide {
    Answer divisor;

    Answer operator()(Answer num) const {
        return num / divisor;
    }
};

/// Replaces every occurrence of from with to in num's digits and parses the result (empty result is 0).
struct Replace {
    std::string from, to;

    Answer operator()(Answer num) const {
        std::string numStr = std::to_string(num);
        std::size_t pos = 0;
        while ((pos = numStr.find(from, pos)) != std::string::npos) {
            numStr.replace(pos, from.length(), to);
            pos += to.length();
        }
        return numStr.empty() ? 0 : parseNumber(numStr);
    }
};

/// Returns num's octal digits read back as a decimal number.
struct ToOctal {
    Answer operator()(Answer num) const {
        Answer res = 0;
        for (Answer scale = 1; num > 0; num /= 8) {
            res += num % 8 * scale;
            if (num >= 8) scale *= 10; // grow only while digits remain, so 8^18 <= num < 8^19 cannot overflow
        }
        return res;
    }
};

/// Drops num's last decimal digit (0 for a single-digit num).
struct Backspace {
    Answer operator()(Answer num) const {
        return num / 10;
    }
};

/// One puzzle operation: maps a number to a number, without side effects.
template <class Op>
concept NumberOperation =
    std::regular_invocable<const Op &, Answer> && std::same_as<std::invoke_result_t<const Op &, Answer>, Answer>;

/// A variant of operations; every alternative must be a NumberOperation.
template <NumberOperation... Ops>
using OperationOf = std::variant<Ops...>;

using Operation = OperationOf<Append, Multiply, Divide, Replace, ToOctal, Backspace>;
using Task = std::vector<Operation>;

/// Creates the operation for token s (*N, /N, A->B, oct, bksp or digits); throws on bad input.
inline Operation parseOperation(std::string_view s) {
    if (s.empty()) {
        throw std::invalid_argument("Operation string cannot be empty");
    }
    if (s.front() == '[' || s.back() == ']') {
        throw std::invalid_argument("Operation string must not be enclosed in []");
    }

    if (s.starts_with('*')) {
        return Multiply{parseNumber(s.substr(1))};
    }
    if (s.starts_with('/')) {
        const Answer divisor = parseNumber(s.substr(1));
        if (divisor == 0) {
            throw std::invalid_argument("Divisor must not be zero");
        }
        return Divide{divisor};
    }
    if (const auto arrow = s.find("->", 1); arrow != std::string_view::npos) {
        const auto from = s.substr(0, arrow);
        const auto to = s.substr(arrow + 2);
        if (!allDigits(from) || !allDigits(to)) {
            throw std::invalid_argument("Replace operands must be digits: '" + std::string(s) + "'");
        }
        return Replace{std::string(from), std::string(to)};
    }
    if (s == "oct") {
        return ToOctal{};
    }
    if (s == "bksp") {
        return Backspace{};
    }
    return Append{parseNumber(s)};
}

inline Task parse(const std::vector<std::string> &lines) {
    if (lines.size() != 1) {
        throw std::invalid_argument("Expected exactly one line of operations");
    }
    const std::string_view s = lines[0];
    Task res;
    const auto n = s.size();
    for (std::size_t i = 0; i < n; ++i) {
        while (i < n && std::isspace(static_cast<unsigned char>(s[i]))) i++;
        if (i == n) break;
        if (s[i] != '[') {
            throw std::invalid_argument("Expected '[' at position " + std::to_string(i));
        }
        i++;
        const auto j = s.find(']', i);
        if (j == std::string_view::npos) {
            throw std::invalid_argument("Unterminated '[' before position " + std::to_string(i));
        }
        res.push_back(parseOperation(s.substr(i, j - i)));
        i = j;
    }
    return res;
}

inline Answer solve(const Task &operations, const int maxOperations,
                    const Answer maxResult = std::numeric_limits<Answer>::max()) {
    std::set<Answer> results;
    std::queue<std::pair<Answer, int>> q; // current number, number of operations applied
    q.emplace(0, 0);
    results.insert(0);

    while (!q.empty()) {
        const auto [num, applied] = q.front();
        q.pop();

        if (applied < maxOperations) {
            for (const auto &operation : operations) {
                const Answer nextNum = std::visit([num](const auto &op) { return op(num); }, operation);
                if (nextNum > maxResult || !results.insert(nextNum).second) {
                    continue; // out of bounds or already processed
                }
                q.emplace(nextNum, applied + 1);
            }
        }
    }
    return std::ranges::fold_left(results, Answer{0}, std::plus<>{});
}

inline Answer star1(const Task &operations) {
    return solve(operations, 3);
}

inline Answer star2(const Task &operations) {
    return solve(operations, std::numeric_limits<int>::max(), 10000 - 1);
}

} // namespace solution
