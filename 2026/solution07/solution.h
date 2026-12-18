#pragma once

#include <cassert>
#include <charconv>
#include <cmath>
#include <format>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "aoc_utils/io_helpers.h"
#include "aoc_utils/point.h"

namespace solution {

using Point = aoc_utils::PointTmpl<int, 2>;

struct At {
    Point pos;
};
struct Bias {
    Point delta;
    std::string from;
};
struct Between {
    std::string a, b;
};
struct Instruction {
    std::string name;
    std::variant<At, Bias, Between> rule;
};
using Task = std::vector<Instruction>;
using Answer = std::string;

namespace detail {

template <class... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};

inline int parseInt(std::string_view s) {
    if (s.starts_with('+')) s.remove_prefix(1);
    int v{};
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || end != s.data() + s.size()) throw std::invalid_argument("Invalid number: " + std::string(s));
    return v;
}

inline Point parseTwoNumbers(std::string_view s) {
    const auto comma = s.find(',');
    if (comma == std::string_view::npos) throw std::invalid_argument("Expected 'x,y': " + std::string(s));
    return {parseInt(s.substr(0, comma)), parseInt(s.substr(comma + 1))};
}

inline Point betweenPoints(const Point &a, const Point &b) {
    assert((a.x() - b.x()) % 2 == 0 && (a.y() - b.y()) % 2 == 0);
    return aoc_utils::midpoint(a, b);
}

} // namespace detail

inline Task parse(const std::vector<std::string> &lines) {
    Task instructions;
    instructions.reserve(lines.size());
    for (const auto &line : lines) {
        const auto words = aoc_utils::split_words(line);
        const auto fail = [&line] { return std::invalid_argument("Unknown instruction: " + line); };
        if (words.size() < 4 || words[1] != "is") throw fail();
        std::string name(words[0]);
        if (words[2] == "at" && words.size() == 4) {
            instructions.emplace_back(std::move(name), At{detail::parseTwoNumbers(words[3])});
        } else if (words[2] == "between" && words.size() == 6 && words[4] == "and") {
            instructions.emplace_back(std::move(name), Between{std::string(words[3]), std::string(words[5])});
        } else if ((words[2].starts_with('-') || words[2].starts_with('+')) && words.size() == 5 && words[3] == "from") {
            instructions.emplace_back(std::move(name), Bias{detail::parseTwoNumbers(words[2]), std::string(words[4])});
        } else {
            throw fail();
        }
    }
    return instructions;
}

inline Answer star1(const Task &instructions) {
    std::map<std::string, std::vector<const Instruction *>> nameToInstructions;
    for (const auto &instr : instructions) {
        nameToInstructions[instr.name].push_back(&instr);
    }
    std::map<std::string, Point> resolved;
    std::set<std::string> inProgress;
    // Returns name's position, or nullopt if no instruction resolves it without
    // going through a name that is already being resolved (a cycle).
    const auto DFS = [&](this auto& self, const std::string &name) -> std::optional<Point> {
        if (auto it = resolved.find(name); it != resolved.end()) return it->second;
        if (!nameToInstructions.contains(name)) {
            throw std::logic_error("Unknown instruction name: " + name);
        }
        if (!inProgress.insert(name).second) return std::nullopt;
        std::optional<Point> res;
        for (const auto *instr : nameToInstructions.at(name)) {
            res = std::visit(
                detail::Overloaded{
                    [](const At &at) -> std::optional<Point> { return at.pos; },
                    [&](const Bias &bias) -> std::optional<Point> {
                        if (auto from = self(bias.from)) {
                            return *from + bias.delta;
                        }
                        return std::nullopt;
                    },
                    [&](const Between &between) -> std::optional<Point> {
                        auto from = self(between.a);
                        auto to = from ? self(between.b) : std::nullopt;
                        if (from && to) return detail::betweenPoints(*from, *to);
                        return std::nullopt;
                    },
                },
                instr->rule);
            if (res) break;
        }
        inProgress.erase(name);
        if (res) resolved.emplace(name, *res);
        return res;
    };
    auto shovel = DFS("SHOVEL");
    if (!shovel) throw std::logic_error("SHOVEL position cannot be determined");
    return std::format("{},{}", shovel->x(), shovel->y());
}

// No sample is published for Part 2; example_input_star2_1.txt is a hand-made system
// (D has two consistent definitions, X only appears on right-hand sides) with X = 6,10.
inline Answer star2(const Task &instructions) {
    // Every name is an unknown; each instruction yields one equation per coordinate,
    // so both coordinates share the same coefficients and differ only in the right-hand side.
    std::map<std::string, int> nameToIndex;
    const auto indexOf = [&nameToIndex](const std::string &name) {
        return nameToIndex.emplace(name, nameToIndex.size()).first->second;
    };
    for (const auto &instr : instructions) {
        indexOf(instr.name);
        std::visit(detail::Overloaded{
                       [](const At &) {},
                       [&](const Bias &bias) { indexOf(bias.from); },
                       [&](const Between &between) {
                           indexOf(between.a);
                           indexOf(between.b);
                       },
                   },
                   instr.rule);
    }
    const int n = nameToIndex.size();
    if (!nameToIndex.contains("X")) throw std::logic_error("Unknown name: X");

    using Num = long double;
    // Row layout: n coefficients, then the x and y right-hand sides.
    std::vector<std::vector<Num>> rows;
    rows.reserve(instructions.size());
    for (const auto &instr : instructions) {
        std::vector<Num> row(n + 2, 0);
        const int self = nameToIndex.at(instr.name);
        std::visit(detail::Overloaded{
                       [&](const At &at) {
                           row[self] = 1;
                           row[n] = at.pos.x();
                           row[n + 1] = at.pos.y();
                       },
                       [&](const Bias &bias) {
                           row[self] += 1;
                           row[nameToIndex.at(bias.from)] -= 1;
                           row[n] = bias.delta.x();
                           row[n + 1] = bias.delta.y();
                       },
                       [&](const Between &between) {
                           row[self] += 2;
                           row[nameToIndex.at(between.a)] -= 1;
                           row[nameToIndex.at(between.b)] -= 1;
                       },
                   },
                   instr.rule);
        rows.push_back(std::move(row));
    }

    // Gauss-Jordan elimination with partial pivoting.
    constexpr Num EPS = 1e-9L;
    const int m = rows.size();
    std::vector<int> pivotRowOfColumn(n, -1);
    int rank = 0;
    for (int col = 0; col < n && rank < m; ++col) {
        int best = rank;
        for (int r = rank + 1; r < m; ++r) {
            if (std::abs(rows[r][col]) > std::abs(rows[best][col])) best = r;
        }
        if (std::abs(rows[best][col]) < EPS) continue;
        std::swap(rows[rank], rows[best]);
        const Num pivot = rows[rank][col];
        for (auto &v : rows[rank]) v /= pivot;
        for (int r = 0; r < m; ++r) {
            if (r == rank || rows[r][col] == 0) continue;
            const Num factor = rows[r][col];
            for (int c = col; c < n + 2; ++c) rows[r][c] -= factor * rows[rank][c];
        }
        pivotRowOfColumn[col] = rank++;
    }

    // Rows without a pivot must be trivially satisfied, otherwise the instructions contradict each other.
    for (int r = rank; r < m; ++r) {
        if (std::abs(rows[r][n]) > 1e-6L || std::abs(rows[r][n + 1]) > 1e-6L) {
            throw std::logic_error("Inconsistent instructions");
        }
    }

    const int xCol = nameToIndex.at("X");
    const int xRow = pivotRowOfColumn[xCol];
    if (xRow < 0) throw std::logic_error("X is not determined");
    for (int c = 0; c < n; ++c) {
        if (c != xCol && std::abs(rows[xRow][c]) > EPS) throw std::logic_error("X is not uniquely determined");
    }
    const auto toInteger = [](Num v) {
        if (std::abs(v - std::round(v)) > 1e-6L) throw std::logic_error("X is not an integer point");
        return std::llround(v);
    };
    return std::format("{},{}", toInteger(rows[xRow][n]), toInteger(rows[xRow][n + 1]));
}

} // namespace solution
