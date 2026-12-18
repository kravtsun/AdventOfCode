#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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

[[nodiscard]] static constexpr int reverseDir(int k) {
    return k ^ 1;
}

// Shapes in the order the old std::map<char, Trace> iterated them ('-' < '7' < 'F' < 'J' < 'L' < '|'),
// so the search tries branches in the same order as before.
static constexpr std::array<std::pair<char, std::uint8_t>, 6> SHAPES = {{
    {'-', 0b1100}, {'7', 0b0110}, {'F', 0b1010}, {'J', 0b0101}, {'L', 0b1001}, {'|', 0b0011},
}};

static constexpr auto MASK = [] consteval {
    std::array<std::uint8_t, 256> t{};
    for (auto [c, m] : SHAPES) t[static_cast<unsigned char>(c)] = m;
    return t;
}();
static constexpr auto SYMBOL = [] consteval {
    std::array<char, 16> t{};
    for (auto [c, m] : SHAPES) t[m] = c;
    return t;
}();

[[nodiscard]] static constexpr unsigned maskOf(char c) {
    return MASK[static_cast<unsigned char>(c)];
}

// True if the pipe at c has an exit in direction k.
[[nodiscard]] static constexpr bool hasExit(char c, int k) {
    return maskOf(c) >> k & 1u;
}

[[nodiscard]] static constexpr std::int64_t timeOf(char c) {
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
[[nodiscard]] static constexpr int shapeCount(unsigned must, unsigned allow) {
    const int need = 2 - std::popcount(must);
    const int available = std::popcount(allow & ~must);
    if (need < 0 || need > available) return 0;
    return need == 0 ? 1 : need == 1 ? available : available * (available - 1) / 2;
}

// must: directions whose neighbour's pipe points at the tile; allow: directions a pipe there may take.
struct Masks {
    unsigned must, allow;
};

// Field padded with a '#' border, stored row-major in one string.
struct Grid {
    int n, m, w;
    std::string g;
    std::array<int, NDIR> off;

    /// Copies the field into a '#'-bordered row-major buffer and precomputes neighbour offsets.
    explicit Grid(const Input &field) : n(field.size()), m(field[0].size()), w(m + 2), g((n + 2) * (m + 2), '#') {
        for (const auto &row : field) {
            if (std::ssize(row) != m) throw std::invalid_argument("Field rows must all have the same length");
        }
        for (auto [i, row] : field | std::views::enumerate) std::ranges::copy(row, g.begin() + (i + 1) * w + 1);
        for (int k = 0; k < NDIR; ++k) off[k] = DI[k] * w + DJ[k];
    }
    /// Returns the number of cells in the padded buffer.
    [[nodiscard]] int size() const { return g.size(); }

    // Lazy view of the four neighbouring indices (the border guarantees they stay in range for real tiles).
    /// Returns the indices of p's four neighbours in T, D, L, R order.
    [[nodiscard]] auto neighbours(int p) const {
        return std::views::iota(0, NDIR) | std::views::transform([this, p](int k) { return p + off[k]; });
    }

    /// Sums each pipe's time weight times (1 + row + 1000 * column) over the unpadded field.
    [[nodiscard]] std::int64_t time() const {
        std::int64_t res = 0;
        for (auto [i, j] : std::views::cartesian_product(std::views::iota(0, n), std::views::iota(0, m))) {
            res += timeOf(g[(i + 1) * w + j + 1]) * (1 + i + j * 1000);
        }
        return res;
    }

    /// Returns the directions a pipe at p must connect (pipes pointing in) and may take (plus '.').
    [[nodiscard]] Masks masks(int p) const {
        Masks r{0, 0};
        for (int k = 0; k < NDIR; ++k) {
            const char nb = g[p + off[k]];
            r.must |= unsigned(hasExit(nb, reverseDir(k))) << k;
            r.allow |= unsigned(nb == '.') << k;
        }
        r.allow |= r.must;
        return r;
    }
};

inline Answer star1(Input field) {
    Grid grid(field);
    auto stack = std::views::iota(0, grid.size()) | std::views::reverse |
                 std::views::filter([&](int p) { return grid.g[p] == '.'; }) | std::ranges::to<std::vector>();
    while (!stack.empty()) {
        const int p = stack.back();
        stack.pop_back();
        if (grid.g[p] != '.') continue;
        const auto [must, allow] = grid.masks(p);
        if (std::popcount(must) > 2) throw std::logic_error("too many connections");
        const unsigned shape = std::popcount(must) == 2 ? must : std::popcount(allow) == 2 ? allow : 0;
        if (!shape) continue;
        grid.g[p] = SYMBOL[shape];
        for (const int q : grid.neighbours(p)) {
            if (grid.g[q] == '.') stack.push_back(q);
        }
    }
    return grid.time();
}

// Backtracking search for a single loop through every non-'#' tile.
// State changes are recorded on a trail and undone on backtrack instead of copying the board.
// Path segments are tracked by their endpoints (partner/len), so closing a loop is detected in O(1).
class Repairer {
public:
    /// Binds to grid and counts the non-'#' tiles the single loop must cover.
    explicit Repairer(Grid &grid) : grid_(grid), partner_(grid.size(), -1), len_(grid.size(), 0) {
        total_ = std::ranges::count_if(grid_.g, [](char c) { return c != '#'; });
    }

    /// Links given pipes, propagates forced tiles, then backtracks; true if a full loop is found.
    [[nodiscard]] bool solve() {
        // Register the tiles given in the input; link each to its already registered upper/left neighbour.
        for (int p = 0; p < grid_.size(); ++p) {
            if (grid_.g[p] == '#' || grid_.g[p] == '.') continue;
            partner_[p] = p;
            len_[p] = 1;
            for (int k : {0, 2}) {
                const int q = p + grid_.off[k];
                if (hasExit(grid_.g[p], k) && hasExit(grid_.g[q], reverseDir(k)) && !link(p, q)) return false;
            }
        }
        auto work = std::views::iota(0, grid_.size()) | std::views::reverse |
                    std::views::filter([&](int p) { return grid_.g[p] == '.'; }) | std::ranges::to<std::vector>();
        if (!propagate(work)) return false;
        // The root checks every tile; deeper levels only re-check around tiles they placed.
        if (!consistent(std::views::iota(0, grid_.size()))) return false;
        return search(0);
    }

private:
    enum class Kind : std::uint8_t { Partner, Len, Tile };
    struct Undo {
        Kind kind;
        int idx, old;
    };

    /// Branches over shapes for the most constrained '.' tile from cursor on; true once none remain.
    bool search(int cursor) {
        while (cursor < grid_.size() && grid_.g[cursor] != '.') ++cursor;
        if (cursor == grid_.size()) return true;

        // Most-constrained damaged tile, first in row-major order. After propagation every
        // damaged tile has at least 2 options, so the first tile with 2 options is the answer.
        int best = -1, bestCount = INT_MAX;
        Masks bestMasks{};
        for (int p = cursor; p < grid_.size() && bestCount > 2; ++p) {
            if (grid_.g[p] != '.') continue;
            const auto masks = grid_.masks(p);
            const int count = shapeCount(masks.must, masks.allow);
            if (count < bestCount) bestCount = count, best = p, bestMasks = masks;
        }

        for (auto [symbol, shape] : SHAPES) {
            if ((shape & bestMasks.must) != bestMasks.must || (shape & ~bestMasks.allow)) continue;
            const std::size_t mark = trail_.size();
            std::vector<int> work, placed;
            if (place(best, symbol, work, placed) && propagate(work, &placed) && consistent(placed) && search(cursor)) {
                return true;
            }
            undo(mark);
        }
        return false;
    }

    /// Sets partner_ or len_ at idx to value, recording the old value on the trail.
    void set(Kind kind, int idx, int value) {
        int &ref = kind == Kind::Partner ? partner_[idx] : len_[idx];
        trail_.push_back({kind, idx, ref});
        ref = value;
    }
    /// Sets tile p to c, recording the old tile on the trail.
    void setTile(int p, char c) {
        trail_.push_back({Kind::Tile, p, grid_.g[p]});
        grid_.g[p] = c;
    }
    /// Reverts all trail entries recorded after mark, newest first.
    void undo(std::size_t mark) {
        while (trail_.size() > mark) {
            const auto [kind, idx, old] = trail_.back();
            trail_.pop_back();
            switch (kind) {
                case Kind::Partner: partner_[idx] = old; break;
                case Kind::Len: len_[idx] = old; break;
                case Kind::Tile: grid_.g[idx] = static_cast<char>(old); break;
            }
        }
    }

    // Joins two segment ends p and q; false if that closes a loop shorter than the whole board.
    /// Joins segment ends p and q; if that closes a loop, returns whether it covers every tile.
    bool link(int p, int q) {
        const int a = partner_[p], b = partner_[q];
        if (a == q) return len_[p] == total_;
        const int len = len_[p] + len_[q];
        set(Kind::Partner, a, b);
        set(Kind::Partner, b, a);
        set(Kind::Len, a, len);
        set(Kind::Len, b, len);
        return true;
    }

    /// Puts symbol at p as a new segment, queues '.' neighbours, links pipes; false on early loop.
    bool place(int p, char symbol, std::vector<int> &work, std::vector<int> &placed) {
        setTile(p, symbol);
        set(Kind::Partner, p, p);
        set(Kind::Len, p, 1);
        placed.push_back(p);
        for (int k = 0; k < NDIR; ++k) {
            const int q = p + grid_.off[k];
            if (grid_.g[q] == '.') work.push_back(q);
            else if (hasExit(symbol, k) && hasExit(grid_.g[q], reverseDir(k)) && !link(p, q)) return false;
        }
        return true;
    }

    // Worklist propagation of forced tiles; false on contradiction.
    /// Repeatedly fills '.' tiles whose shape is forced, logging them in placed; false on conflict.
    bool propagate(std::vector<int> &work, std::vector<int> *placed = nullptr) {
        std::vector<int> scratch;
        if (!placed) placed = &scratch;
        while (!work.empty()) {
            const int p = work.back();
            work.pop_back();
            if (grid_.g[p] != '.') continue;
            const auto [must, allow] = grid_.masks(p);
            const int nConn = std::popcount(must);
            if (nConn > 2) return false;
            const unsigned shape = nConn == 2 ? must : std::popcount(allow) == 2 ? allow : 0;
            if (shape && !place(p, SYMBOL[shape], work, *placed)) return false;
        }
        return true;
    }

    // Every damaged tile near a change still has an option, and every placed tile agrees with its neighbours.
    /// Checks changed tiles and neighbours: '.' tiles keep an option, pipes match their neighbours.
    template <std::ranges::input_range R>
    bool consistent(R &&changed) const {
        const auto ok = [&](int p) {
            if (p < 0 || p >= grid_.size()) return true;
            const char c = grid_.g[p];
            if (c == '#') return true;
            const auto [must, allow] = grid_.masks(p);
            if (c == '.') return shapeCount(must, allow) > 0;
            const unsigned shape = maskOf(c);
            return (shape & must) == must && !(shape & ~allow);
        };
        return std::ranges::all_of(changed, [&](int p) {
            return ok(p) && std::ranges::all_of(grid_.neighbours(p), ok);
        });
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
