#pragma once

#include <algorithm>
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

static constexpr int DI[] = {-1, +1, 0, 0};
static constexpr int DJ[] = {0, 0, -1, +1};
static constexpr int NDIR = 4;

using Field = std::vector<std::string>;
using Input = std::vector<Field>;
using Answer = std::int64_t;
using pii = std::pair<int, int>;

static inline auto isGoodPoint(const Field &field, const pii &p) {
    const int n = field.size();
    const int m = field[0].size();
    return p.first >= 0 && p.first < n && p.second >= 0 && p.second < m && field[p.first][p.second] != '#';
}

inline Input parse(const std::vector<std::string> &lines) {
    std::vector<Field> fields;
    Field nextField;
    for (const auto & l : lines) {
        if (l.empty()) {
            if (!nextField.empty()) fields.push_back(nextField);
            nextField.clear();
        } else {
            nextField.push_back(l);
        }
    }
    if (!nextField.empty()) {
        fields.push_back(nextField);
    }
    return fields;
}

namespace detail {

// Flat view of a region: cell c = i * m + j, step[c * NDIR + k] is the cell a
// robot on c reaches with instruction k (c itself when a wall is in the way).
struct Grid {
    int n = 0, m = 0;
    std::vector<int> step;
    std::vector<int> toShelter;  // BFS distance to the nearest shelter, INT_MAX if unreachable

    /// Builds the per-direction step table and BFS distances to the nearest shelter.
    explicit Grid(const Field &field) : n(field.size()), m(field[0].size()), step(n * m * NDIR), toShelter(n * m, INT_MAX) {
        for (const auto &row : field) {
            if (std::ssize(row) != m) throw std::invalid_argument("Field rows must all have the same length");
        }
        std::vector<int> bfs;
        for (auto [i, j] : std::views::cartesian_product(std::views::iota(0, n), std::views::iota(0, m))) {
            const int c = i * m + j;
            for (int k = 0; k < NDIR; ++k) {
                const pii to{i + DI[k], j + DJ[k]};
                step[c * NDIR + k] = isGoodPoint(field, to) ? to.first * m + to.second : c;
            }
            if (field[i][j] == 'S') {
                toShelter[c] = 0;
                bfs.push_back(c);
            }
        }
        for (size_t head = 0; head < bfs.size(); ++head) {
            const int c = bfs[head];
            for (int k = 0; k < NDIR; ++k) {
                const int next = step[c * NDIR + k];
                if (toShelter[next] == INT_MAX) {
                    toShelter[next] = toShelter[c] + 1;
                    bfs.push_back(next);
                }
            }
        }
    }
};

}  // namespace detail

// Each robot walks to its nearest shelter, ignoring the other robots.
inline Answer star1(const Input &fields) {
    int64_t allFieldsResult = 1;
    for (const auto &field : fields) {
        const detail::Grid grid(field);
        int64_t thisFieldResult = 0;
        for (auto [i, j] : std::views::cartesian_product(std::views::iota(0, grid.n), std::views::iota(0, grid.m))) {
            if (field[i][j] != '@') continue;
            const int d = grid.toShelter[i * grid.m + j];
            if (d == INT_MAX) throw std::logic_error("a robot cannot reach any shelter");
            thisFieldResult += d;
        }
        allFieldsResult *= thisFieldResult;
    }
    return allFieldsResult;
}

// Broadcast mode: one instruction moves every robot of the region that can move.
// Robots never share a tile, so a robot blocked by another robot stays put; a
// column of robots moving the same way advances together (the front one first).
// Robots are interchangeable, so a state is the sorted list of their cells.
inline Answer star2(const Input &fields) {
    int64_t allFieldsResult = 1;

    for (const auto &field : fields) {
        const detail::Grid grid(field);
        const int n = grid.n;
        const int m = grid.m;
        if (n * m >= (1 << 16)) throw std::length_error("region too large for 16-bit cell encoding");
        std::vector<uint16_t> start;
        int shelters = 0;
        for (auto [i, j] : std::views::cartesian_product(std::views::iota(0, n), std::views::iota(0, m))) {
            if (field[i][j] == '@') start.push_back(static_cast<uint16_t>(i * m + j));
            if (field[i][j] == 'S') ++shelters;
        }
        if ((int)start.size() > shelters) throw std::logic_error("more robots than shelters");
        const size_t R = start.size();
        if (R == 0) {
            allFieldsResult *= 0;
            continue;
        }

        // Admissible heuristic: one broadcast moves a robot by at most one tile, so
        // the farthest robot (ignoring other robots) needs at least that many steps.
        const auto singleHeuristic = [&](const uint16_t *cells) {
            int h = 0;
            for (size_t r = 0; r < R; ++r) h = std::max(h, grid.toShelter[cells[r]]);
            return h;  // INT_MAX when some robot can never reach a shelter
        };
        if (singleHeuristic(start.data()) == INT_MAX) throw std::logic_error("a robot cannot reach any shelter");

        // Stronger heuristic when every robot is alone in its connected component:
        // robots then never block each other, so for every pair of robots the exact
        // number of broadcasts that brings both onto shelters (ignoring the others)
        // is a lower bound, and the maximum over pairs is still consistent.
        std::vector<int> comp(n * m, -1);  // component id of a free cell
        std::vector<int> local(n * m, -1);  // index of a free cell within its component
        std::vector<std::vector<int>> compCells;
        for (int c0 = 0; c0 < n * m; ++c0) {
            if (field[c0 / m][c0 % m] == '#' || comp[c0] >= 0) continue;
            auto &cs = compCells.emplace_back();
            comp[c0] = compCells.size() - 1;
            cs.push_back(c0);
            for (size_t head = 0; head < cs.size(); ++head) {
                for (int k = 0; k < NDIR; ++k) {
                    const int to = grid.step[cs[head] * NDIR + k];
                    if (comp[to] < 0) {
                        comp[to] = comp[c0];
                        cs.push_back(to);
                    }
                }
            }
            for (size_t t = 0; t < cs.size(); ++t) local[cs[t]] = t;
        }
        std::vector<int> robotOfComp(compCells.size(), -1);
        bool independent = R >= 3;  // with two robots the pair table is the whole search
        for (size_t r = 0; r < R && independent; ++r) {
            if (robotOfComp[comp[start[r]]] >= 0) independent = false;
            robotOfComp[comp[start[r]]] = r;
        }
        std::vector<int> robotComp(R);
        for (size_t r = 0; r < R; ++r) robotComp[r] = comp[start[r]];
        // pairDist[a * R + b] (a < b): table over (local cell of a, local cell of b).
        std::vector<std::vector<uint16_t>> pairDist(independent ? R * R : 0);
        if (independent) {
            // pred[(c * NDIR + k)]: cells that instruction k moves onto c.
            std::vector<std::vector<int>> pred(n * m * NDIR);
            for (int c = 0; c < n * m; ++c) {
                if (comp[c] < 0) continue;
                for (int k = 0; k < NDIR; ++k) pred[grid.step[c * NDIR + k] * NDIR + k].push_back(c);
            }
            for (size_t a = 0; a < R; ++a) {
                for (size_t b = a + 1; b < R; ++b) {
                    const auto &ca = compCells[robotComp[a]];
                    const auto &cb = compCells[robotComp[b]];
                    const int sb = cb.size();
                    auto &table = pairDist[a * R + b];
                    table.assign(ca.size() * sb, UINT16_MAX);
                    std::vector<int> bfs;
                    for (size_t x = 0; x < ca.size(); ++x) {
                        if (grid.toShelter[ca[x]] != 0) continue;
                        for (int y = 0; y < sb; ++y) {
                            if (grid.toShelter[cb[y]] != 0) continue;
                            table[x * sb + y] = 0;
                            bfs.push_back(x * sb + y);
                        }
                    }
                    for (size_t head = 0; head < bfs.size(); ++head) {
                        const int s = bfs[head];
                        const int x = ca[s / sb], y = cb[s % sb];
                        for (int k = 0; k < NDIR; ++k) {
                            for (int px : pred[x * NDIR + k]) {
                                for (int py : pred[y * NDIR + k]) {
                                    const int ps = local[px] * sb + local[py];
                                    if (table[ps] == UINT16_MAX) {
                                        table[ps] = table[s] + 1;
                                        bfs.push_back(ps);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        std::vector<int> robotAt(R);  // scratch: cell of robot r in the state being scored
        const auto heuristic = [&](const uint16_t *cells) {
            const int h = singleHeuristic(cells);
            if (!independent || h == INT_MAX) return h;
            for (size_t t = 0; t < R; ++t) robotAt[robotOfComp[comp[cells[t]]]] = cells[t];
            int best = h;
            for (size_t a = 0; a < R; ++a) {
                for (size_t b = a + 1; b < R; ++b) {
                    const int sb = compCells[robotComp[b]].size();
                    const int v = pairDist[a * R + b][local[robotAt[a]] * sb + local[robotAt[b]]];
                    if (v == UINT16_MAX) return INT_MAX;  // this pair can never be sheltered together
                    best = std::max(best, v);
                }
            }
            return best;
        };

        // States live in a flat pool (R cells each, sorted) and are interned through
        // an open-addressing hash table of state ids.
        std::vector<uint16_t> pool;
        std::vector<int> dist;
        std::vector<uint64_t> hashes;  // full hash of every state, to skip most key comparisons
        std::vector<int> table(1 << 12, -1);
        size_t mask = table.size() - 1;
        const auto hashOf = [&](const uint16_t *cells) {
            uint64_t h = 0;
            for (size_t r = 0; r < R; ++r) h = (h ^ cells[r]) * 0x9E3779B97F4A7C15ull;
            return h ^ (h >> 32);
        };
        const auto sameCells = [&](const uint16_t *a, const uint16_t *b) {
            for (size_t r = 0; r < R; ++r) {
                if (a[r] != b[r]) return false;
            }
            return true;
        };
        // Returns the slot holding the state, or the empty slot where it belongs.
        const auto slotOf = [&](const uint16_t *cells, uint64_t h) {
            size_t slot = h & mask;
            for (; table[slot] >= 0; slot = (slot + 1) & mask) {
                const int id = table[slot];
                if (hashes[id] == h && sameCells(cells, pool.data() + id * R)) break;
            }
            return slot;
        };
        const auto addState = [&](const uint16_t *cells, uint64_t h, size_t slot, int d) {
            const int id = dist.size();
            pool.insert(pool.end(), cells, cells + R);
            dist.push_back(d);
            hashes.push_back(h);
            table[slot] = id;
            if (2 * dist.size() > table.size()) {  // keep load factor <= 1/2
                std::vector<int> bigger(table.size() * 2, -1);
                mask = bigger.size() - 1;
                for (int s = 0; s < (int)dist.size(); ++s) {
                    size_t pos = hashes[s] & mask;
                    while (bigger[pos] >= 0) pos = (pos + 1) & mask;
                    bigger[pos] = s;
                }
                table.swap(bigger);
            }
            return id;
        };

        if (heuristic(start.data()) == INT_MAX) throw std::logic_error("region has no solution");
        std::ranges::sort(start);
        {
            const uint64_t h0 = hashOf(start.data());
            addState(start.data(), h0, slotOf(start.data(), h0), 0);
        }
        // A* with a bucket queue indexed by f = g + h (f never decreases: h is consistent).
        std::vector<std::vector<int>> buckets(heuristic(start.data()) + 1);
        buckets.back().push_back(0);

        int thisFieldResult = -1;
        std::vector<char> occupied(n * m);
        std::vector<uint16_t> cells(R), next(R);
        for (size_t f = 0; f < buckets.size() && thisFieldResult < 0; ++f) {
            for (size_t idx = 0; idx < buckets[f].size(); ++idx) {
                const int id = buckets[f][idx];
                for (size_t r = 0; r < R; ++r) cells[r] = pool[id * R + r];
                const int d = dist[id];
                const int h = heuristic(cells.data());
                if (d + h != (int)f) continue;  // stale entry
                if (h == 0) {  // every robot is on a shelter
                    thisFieldResult = d;
                    break;
                }
                for (int k = 0; k < NDIR; ++k) {
                    // Robots furthest along direction k go first so that a robot can
                    // step into the tile its neighbour has just left. Cells are sorted
                    // by (row, column), so that is ascending order for up/left and
                    // descending order for down/right; robots that tie (same row for
                    // up/down) never compete for a tile.
                    for (size_t r = 0; r < R; ++r) next[r] = cells[r];
                    for (auto c : next) occupied[c] = 1;
                    const bool forward = DI[k] + DJ[k] < 0;
                    for (size_t t = 0; t < R; ++t) {
                        auto &c = next[forward ? t : R - 1 - t];
                        const int to = grid.step[c * NDIR + k];
                        if (occupied[to]) continue;  // wall (to == c) or another robot
                        occupied[c] = 0;
                        occupied[to] = 1;
                        c = static_cast<uint16_t>(to);
                    }
                    for (auto c : next) occupied[c] = 0;
                    // Only vertical moves can reorder the cells; insertion sort is
                    // cheap on the nearly sorted result.
                    for (size_t a = 1; a < R; ++a) {
                        const auto v = next[a];
                        size_t b = a;
                        for (; b > 0 && next[b - 1] > v; --b) next[b] = next[b - 1];
                        next[b] = v;
                    }
                    const int nh = heuristic(next.data());
                    if (nh == INT_MAX) continue;  // robots never leave their component, so this is a dead state
                    const uint64_t nhash = hashOf(next.data());
                    const size_t slot = slotOf(next.data(), nhash);
                    int nid = table[slot];
                    if (nid >= 0) {
                        if (dist[nid] <= d + 1) continue;
                        dist[nid] = d + 1;
                    } else {
                        nid = addState(next.data(), nhash, slot, d + 1);
                    }
                    const size_t nf = d + 1 + nh;
                    if (nf >= buckets.size()) buckets.resize(nf + 1);
                    buckets[nf].push_back(nid);
                }
            }
        }
        if (thisFieldResult < 0) throw std::logic_error("region has no solution");
        allFieldsResult *= thisFieldResult;
    }
    return allFieldsResult;
}

} // namespace solution
