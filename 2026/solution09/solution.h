#pragma once

#include <bits/stdc++.h>

namespace solution {

using Input = std::vector<std::string>;
using Answer = std::int64_t;

inline Input parse(const std::vector<std::string> &lines) {
    return lines;
}

// Directions T, D, L, R as bits 0..3; reverse(k) == k ^ 1.
static constexpr int NDIR = 4;
static constexpr int DI[] = {-1, +1, 0, 0};
static constexpr int DJ[] = {0, 0, -1, +1};

// Shapes in the order the old std::map<char, Trace> iterated them ('-' < '7' < 'F' < 'J' < 'L' < '|'),
// so the search tries branches in the same order as before.
static constexpr std::array<std::pair<char, std::uint8_t>, 6> SHAPES = {{
    {'-', 0b1100}, {'7', 0b0110}, {'F', 0b1010}, {'J', 0b0101}, {'L', 0b1001}, {'|', 0b0011},
}};

static constexpr auto MASK = [] {
    std::array<std::uint8_t, 256> t{};
    for (auto [c, m] : SHAPES) t[static_cast<unsigned char>(c)] = m;
    return t;
}();
static constexpr auto SYMBOL = [] {
    std::array<char, 16> t{};
    for (auto [c, m] : SHAPES) t[m] = c;
    return t;
}();

static inline unsigned maskOf(char c) {
    return MASK[static_cast<unsigned char>(c)];
}

static inline std::int64_t timeOf(char c) {
    switch (c) {
        case '|': return 2;
        case '-': return 3;
        case 'F': return 5;
        case '7': return 7;
        case 'L': return 11;
        case 'J': return 13;
        default: return 0;
    }
}

// Number of two-exit shapes s with must <= s <= allow.
static inline int shapeCount(unsigned must, unsigned allow) {
    const int need = 2 - std::popcount(must);
    const int free = std::popcount(allow & ~must);
    if (need < 0 || need > free) return 0;
    return need == 0 ? 1 : need == 1 ? free : free * (free - 1) / 2;
}

// Field padded with a '#' border, stored row-major in one string.
struct Grid {
    int n, m, w;
    std::string g;
    std::array<int, NDIR> off;

    explicit Grid(const Input &field) : n(field.size()), m(field[0].size()), w(m + 2), g((n + 2) * (m + 2), '#') {
        for (int i = 0; i < n; ++i) std::copy(field[i].begin(), field[i].end(), g.begin() + (i + 1) * w + 1);
        for (int k = 0; k < NDIR; ++k) off[k] = DI[k] * w + DJ[k];
    }
    int size() const { return g.size(); }

    std::int64_t time() const {
        std::int64_t res = 0;
        for (int p = 0; p < size(); ++p) {
            if (const auto t = timeOf(g[p])) res += t * (1 + (p / w - 1) + (p % w - 1) * 1000);
        }
        return res;
    }

    // must: directions whose neighbour's pipe points at p; allow: directions a pipe at p may take.
    void neighbourMasks(int p, unsigned &must, unsigned &allow) const {
        must = allow = 0;
        for (int k = 0; k < NDIR; ++k) {
            const char nb = g[p + off[k]];
            must |= (maskOf(nb) >> (k ^ 1) & 1u) << k;
            allow |= unsigned(nb == '.') << k;
        }
        allow |= must;
    }
};

inline Answer star1(Input field) {
    Grid grid(field);
    std::vector<int> stack;
    for (int p = grid.size() - 1; p >= 0; --p) {
        if (grid.g[p] == '.') stack.push_back(p);
    }
    while (!stack.empty()) {
        const int p = stack.back();
        stack.pop_back();
        if (grid.g[p] != '.') continue;
        unsigned must, allow;
        grid.neighbourMasks(p, must, allow);
        if (std::popcount(must) > 2) throw std::logic_error("too many connections");
        const unsigned shape = std::popcount(must) == 2 ? must : std::popcount(allow) == 2 ? allow : 0;
        if (!shape) continue;
        grid.g[p] = SYMBOL[shape];
        for (int k = 0; k < NDIR; ++k) {
            if (grid.g[p + grid.off[k]] == '.') stack.push_back(p + grid.off[k]);
        }
    }
    return grid.time();
}

// Backtracking search for a single loop through every non-'#' tile.
// State changes are recorded on a trail and undone on backtrack instead of copying the board.
// Path segments are tracked by their endpoints (partner/len), so closing a loop is detected in O(1).
class Repairer {
public:
    explicit Repairer(Grid &grid) : grid_(grid), partner_(grid.size(), -1), len_(grid.size(), 0) {
        total_ = std::ranges::count_if(grid_.g, [](char c) { return c != '#'; });
    }

    bool solve() {
        // Register the tiles given in the input; link each to its already registered upper/left neighbour.
        for (int p = 0; p < grid_.size(); ++p) {
            if (grid_.g[p] == '#' || grid_.g[p] == '.') continue;
            partner_[p] = p;
            len_[p] = 1;
            for (int k : {0, 2}) {
                const int q = p + grid_.off[k];
                if ((maskOf(grid_.g[p]) >> k & 1) && (maskOf(grid_.g[q]) >> (k ^ 1) & 1) && !link(p, q)) return false;
            }
        }
        std::vector<int> work;
        for (int p = grid_.size() - 1; p >= 0; --p) {
            if (grid_.g[p] == '.') work.push_back(p);
        }
        if (!propagate(work)) return false;
        // The root checks every tile; deeper levels only re-check around tiles they placed.
        std::vector<int> all(grid_.size());
        std::iota(all.begin(), all.end(), 0);
        if (!consistent(all)) return false;
        return search(0);
    }

private:
    struct Undo {
        int kind, idx, old;
    };

    bool search(int cursor) {
        while (cursor < grid_.size() && grid_.g[cursor] != '.') ++cursor;
        if (cursor == grid_.size()) return true;

        // Most-constrained damaged tile, first in row-major order. After propagation every
        // damaged tile has at least 2 options, so the first tile with 2 options is the answer.
        int best = -1, bestCount = INT_MAX;
        unsigned bestMust = 0, bestAllow = 0;
        for (int p = cursor; p < grid_.size() && bestCount > 2; ++p) {
            if (grid_.g[p] != '.') continue;
            unsigned must, allow;
            grid_.neighbourMasks(p, must, allow);
            const int count = shapeCount(must, allow);
            if (count < bestCount) bestCount = count, best = p, bestMust = must, bestAllow = allow;
        }

        for (auto [symbol, shape] : SHAPES) {
            if ((shape & bestMust) != bestMust || (shape & ~bestAllow)) continue;
            const size_t mark = trail_.size();
            std::vector<int> work, placed;
            if (place(best, symbol, work, placed) && propagate(work, &placed) && consistent(placed) && search(cursor)) {
                return true;
            }
            undo(mark);
        }
        return false;
    }

    void set(int kind, int idx, int value) {
        int &ref = kind == 0 ? partner_[idx] : len_[idx];
        trail_.push_back({kind, idx, ref});
        ref = value;
    }
    void setTile(int p, char c) {
        trail_.push_back({2, p, grid_.g[p]});
        grid_.g[p] = c;
    }
    void undo(size_t mark) {
        while (trail_.size() > mark) {
            const auto [kind, idx, old] = trail_.back();
            trail_.pop_back();
            if (kind == 0) partner_[idx] = old;
            else if (kind == 1) len_[idx] = old;
            else grid_.g[idx] = static_cast<char>(old);
        }
    }

    // Joins two segment ends p and q; false if that closes a loop shorter than the whole board.
    bool link(int p, int q) {
        const int a = partner_[p], b = partner_[q];
        if (a == q) return len_[p] == total_;
        const int len = len_[p] + len_[q];
        set(0, a, b);
        set(0, b, a);
        set(1, a, len);
        set(1, b, len);
        return true;
    }

    bool place(int p, char symbol, std::vector<int> &work, std::vector<int> &placed) {
        setTile(p, symbol);
        set(0, p, p);
        set(1, p, 1);
        placed.push_back(p);
        const unsigned shape = maskOf(symbol);
        for (int k = 0; k < NDIR; ++k) {
            const int q = p + grid_.off[k];
            if (grid_.g[q] == '.') work.push_back(q);
            else if ((shape >> k & 1) && (maskOf(grid_.g[q]) >> (k ^ 1) & 1) && !link(p, q)) return false;
        }
        return true;
    }

    // Worklist propagation of forced tiles; false on contradiction.
    bool propagate(std::vector<int> &work, std::vector<int> *placed = nullptr) {
        std::vector<int> scratch;
        if (!placed) placed = &scratch;
        while (!work.empty()) {
            const int p = work.back();
            work.pop_back();
            if (grid_.g[p] != '.') continue;
            unsigned must, allow;
            grid_.neighbourMasks(p, must, allow);
            const int nConn = std::popcount(must);
            if (nConn > 2) return false;
            const unsigned shape = nConn == 2 ? must : std::popcount(allow) == 2 ? allow : 0;
            if (shape && !place(p, SYMBOL[shape], work, *placed)) return false;
        }
        return true;
    }

    // Every damaged tile near a change still has an option, and every placed tile agrees with its neighbours.
    bool consistent(const std::vector<int> &changed) const {
        auto ok = [&](int p) {
            const char c = grid_.g[p];
            if (c == '#') return true;
            unsigned must, allow;
            grid_.neighbourMasks(p, must, allow);
            if (c == '.') return shapeCount(must, allow) > 0;
            const unsigned shape = maskOf(c);
            return (shape & must) == must && !(shape & ~allow);
        };
        for (int p : changed) {
            if (!ok(p)) return false;
            for (int k = 0; k < NDIR; ++k) {
                if (p + grid_.off[k] >= 0 && p + grid_.off[k] < grid_.size() && !ok(p + grid_.off[k])) return false;
            }
        }
        return true;
    }

    Grid &grid_;
    std::vector<int> partner_, len_;
    std::vector<Undo> trail_;
    int total_;
};

inline Answer star2(Input field) {
    Grid grid(field);
    if (!Repairer(grid).solve()) {
        throw std::logic_error("cycle not found");
    }
    return grid.time();
}

} // namespace solution
