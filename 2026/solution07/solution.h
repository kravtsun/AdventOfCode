#pragma once

#include <cassert>
#include <cmath>
#include <format>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace solution {

struct Instruction {
    std::string name;
    enum class Type {AT, BIAS, BETWEEN};
    Type type;
    std::vector<std::string> parameters;
};
using Task = std::vector<Instruction>;
using Answer = std::string;
using pii = std::pair<int, int>;

inline Task parse(const std::vector<std::string> &lines) {
    std::vector<Instruction> instructions;
    instructions.reserve(lines.size());
    for (const auto& s : lines) {
        std::istringstream is(s);
        std::string name;
        is >> name;
        std::string tmp;
        is >> tmp;
        assert(tmp == "is");
        is >> tmp;
        if (tmp[0] == '-' || tmp[0] == '+') {
            auto bias = tmp;
            is >> tmp;
            assert(tmp == "from");
            is >> tmp;
            auto from = tmp;
            instructions.emplace_back(name, Instruction::Type::BIAS, std::vector<std::string>{bias, from});
        } else if (tmp == "at") {
            is >> tmp;
            auto at = tmp;
            instructions.emplace_back(name, Instruction::Type::AT, std::vector<std::string>{at});
        } else if (tmp == "between") {
            is >> tmp;
            auto from = tmp;
            is >> tmp;
            assert(tmp == "and");
            is >> tmp;
            auto to = tmp;
            instructions.emplace_back(name, Instruction::Type::BETWEEN, std::vector<std::string>{from, to});
        } else {
            throw std::logic_error("Unknown instruction: " + s);
        }
    }
    return instructions;
}

static auto parseTwoNumbers(const std::string &s) {
    std::istringstream is(s);
    int a, b;
    char c;
    is >> a >> c >> b;
    assert(c == ',');
    return std::make_pair(a, b);
}

static inline auto betweenPoints(pii a, pii b) {
    assert((a.first - b.first) % 2 == 0 && (a.second - b.second) % 2 == 0);
    return std::make_pair(std::midpoint(a.first, b.first), std::midpoint(a.second, b.second));
}

inline Answer star1(const Task &instructions) {
    std::map<std::string, std::vector<Instruction>> nameToInstructions;
    for (const auto &instr : instructions) {
        nameToInstructions[instr.name].push_back(instr);
    }
    std::map<std::string, pii> resolved;
    std::set<std::string> inProgress;
    // Returns name's position, or nullopt if no instruction resolves it without
    // going through a name that is already being resolved (a cycle).
    const auto DFS = [&](this auto& self, const std::string &name) -> std::optional<pii> {
        if (auto it = resolved.find(name); it != resolved.end()) return it->second;
        if (!nameToInstructions.contains(name)) {
            throw std::logic_error("Unknown instruction name: " + name);
        }
        if (!inProgress.insert(name).second) return std::nullopt;
        std::optional<pii> res;
        for (auto const &instr : nameToInstructions.at(name)) {
            if (instr.type == Instruction::Type::AT) {
                res = parseTwoNumbers(instr.parameters[0]);
            } else if (instr.type == Instruction::Type::BIAS) {
                if (auto from = self(instr.parameters[1])) {
                    auto bias = parseTwoNumbers(instr.parameters[0]);
                    res = pii{from->first + bias.first, from->second + bias.second};
                }
            } else if (instr.type == Instruction::Type::BETWEEN) {
                auto from = self(instr.parameters[0]);
                auto to = from ? self(instr.parameters[1]) : std::nullopt;
                if (from && to) res = betweenPoints(*from, *to);
            } else {
                throw std::logic_error("Unknown instruction type");
            }
            if (res) break;
        }
        inProgress.erase(name);
        if (res) resolved.emplace(name, *res);
        return res;
    };
    auto shovel = DFS("SHOVEL");
    if (!shovel) throw std::logic_error("SHOVEL position cannot be determined");
    return std::format("{},{}", shovel->first, shovel->second);
}

inline Answer star2(const Task &instructions) {
    // Every name is an unknown; each instruction yields one equation per coordinate,
    // so both coordinates share the same coefficients and differ only in the right-hand side.
    std::map<std::string, int> nameToIndex;
    const auto indexOf = [&nameToIndex](const std::string &name) {
        return nameToIndex.emplace(name, nameToIndex.size()).first->second;
    };
    for (const auto &instr : instructions) {
        indexOf(instr.name);
        if (instr.type == Instruction::Type::BIAS) indexOf(instr.parameters[1]);
        if (instr.type == Instruction::Type::BETWEEN) {
            indexOf(instr.parameters[0]);
            indexOf(instr.parameters[1]);
        }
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
        if (instr.type == Instruction::Type::AT) {
            const auto at = parseTwoNumbers(instr.parameters[0]);
            row[self] = 1;
            row[n] = at.first;
            row[n + 1] = at.second;
        } else if (instr.type == Instruction::Type::BIAS) {
            const auto bias = parseTwoNumbers(instr.parameters[0]);
            row[self] += 1;
            row[nameToIndex.at(instr.parameters[1])] -= 1;
            row[n] = bias.first;
            row[n + 1] = bias.second;
        } else if (instr.type == Instruction::Type::BETWEEN) {
            row[self] += 2;
            row[nameToIndex.at(instr.parameters[0])] -= 1;
            row[nameToIndex.at(instr.parameters[1])] -= 1;
        } else {
            throw std::logic_error("Unknown instruction type");
        }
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
    return std::format("{},{}", std::llround(rows[xRow][n]), std::llround(rows[xRow][n + 1]));
}

} // namespace solution
