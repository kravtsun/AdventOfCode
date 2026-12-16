#pragma once

#include <bits/stdc++.h>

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

inline Answer star1(const Input &fields) {
    int64_t allFieldsResult = 1;
    for (const auto &field : fields) {
        const int n = field.size();
        const int m = field[0].size();
        using pii = std::pair<int, int>;
        std::vector<pii> startPositions;
        std::vector<pii> finishPositions;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (field[i][j] == '@') {
                    startPositions.emplace_back(i, j);
                } else if (field[i][j] == 'S') {
                    finishPositions.emplace_back(i, j);
                }
            }
        }
        int thisFieldResult = 0;
        std::vector<std::vector<int>> d(n, std::vector<int>(m, INT_MAX));

        for (auto v : startPositions) {
            std::queue<pii> q;
            d[v.first][v.second] = 0;
            q.push(v);
            while (!q.empty()) {
                auto from = q.front();
                q.pop();

                if (field[from.first][from.second] == 'S') {
                    thisFieldResult += d[from.first][from.second];
                    break;
                }

                for (int k = 0; k < NDIR; ++k) {
                    pii to{from.first + DI[k], from.second + DJ[k]};
                    if (isGoodPoint(field, to) && d[to.first][to.second] == INT_MAX) {
                        d[to.first][to.second] = d[from.first][from.second] + 1;
                        q.push(to);
                    }
                }
            }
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
        const int n = field.size();
        const int m = field[0].size();
        if (n * m >= (1 << 16)) throw std::length_error("region too large for 16-bit cell encoding");
        std::vector<uint16_t> start;
        int shelters = 0;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (field[i][j] == '@') start.push_back(static_cast<uint16_t>(i * m + j));
                if (field[i][j] == 'S') ++shelters;
            }
        }
        if ((int)start.size() > shelters) throw std::logic_error("more robots than shelters");

        const auto toKey = [](const std::vector<uint16_t> &cells) {
            return std::string(reinterpret_cast<const char *>(cells.data()), cells.size() * sizeof(uint16_t));
        };
        const auto allSafe = [&](const std::vector<uint16_t> &cells) {
            return std::all_of(cells.begin(), cells.end(), [&](uint16_t c) { return field[c / m][c % m] == 'S'; });
        };

        // Admissible heuristic: one broadcast moves a robot by at most one tile, so
        // the farthest robot (ignoring other robots) needs at least that many steps.
        std::vector<int> toShelter(n * m, INT_MAX);
        {
            std::queue<int> bfs;
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < m; ++j) {
                    if (field[i][j] == 'S') {
                        toShelter[i * m + j] = 0;
                        bfs.push(i * m + j);
                    }
                }
            }
            while (!bfs.empty()) {
                const int c = bfs.front();
                bfs.pop();
                for (int k = 0; k < NDIR; ++k) {
                    const pii to{c / m + DI[k], c % m + DJ[k]};
                    if (!isGoodPoint(field, to)) continue;
                    const int next = to.first * m + to.second;
                    if (toShelter[next] == INT_MAX) {
                        toShelter[next] = toShelter[c] + 1;
                        bfs.push(next);
                    }
                }
            }
        }
        const auto heuristic = [&](const std::vector<uint16_t> &cells) {
            int h = 0;
            for (auto c : cells) h = std::max(h, toShelter[c]);
            return h;  // INT_MAX when some robot can never reach a shelter
        };

        std::sort(start.begin(), start.end());
        std::unordered_map<std::string, int> dist;
        dist[toKey(start)] = 0;
        // A* with a bucket queue indexed by f = g + h (f never decreases: h is consistent).
        if (heuristic(start) == INT_MAX) throw std::logic_error("a robot cannot reach any shelter");
        std::vector<std::vector<std::vector<uint16_t>>> buckets(heuristic(start) + 1);
        buckets.back().push_back(start);

        int thisFieldResult = -1;
        std::vector<char> occupied(n * m);
        for (size_t f = 0; f < buckets.size() && thisFieldResult < 0; ++f) {
            for (size_t idx = 0; idx < buckets[f].size() && thisFieldResult < 0; ++idx) {
                // Copy: pushing into buckets below may reallocate and invalidate a reference.
                const auto cells = buckets[f][idx];
                const int d = dist[toKey(cells)];
                if (d + heuristic(cells) != (int)f) continue;  // stale entry
                if (allSafe(cells)) {
                    thisFieldResult = d;
                    break;
                }
                for (int k = 0; k < NDIR; ++k) {
                    // Robots furthest along direction k go first so that a robot can
                    // step into the tile its neighbour has just left.
                    auto order = cells;
                    std::sort(order.begin(), order.end(), [&](uint16_t a, uint16_t b) {
                        const int pa = (a / m) * DI[k] + (a % m) * DJ[k];
                        const int pb = (b / m) * DI[k] + (b % m) * DJ[k];
                        return pa > pb;
                    });
                    for (auto c : order) occupied[c] = 1;
                    for (auto &c : order) {
                        const pii to{c / m + DI[k], c % m + DJ[k]};
                        if (!isGoodPoint(field, to)) continue;
                        const auto next = static_cast<uint16_t>(to.first * m + to.second);
                        if (occupied[next]) continue;
                        occupied[c] = 0;
                        occupied[next] = 1;
                        c = next;
                    }
                    for (auto c : order) occupied[c] = 0;
                    std::sort(order.begin(), order.end());
                    const auto key = toKey(order);
                    const auto it = dist.find(key);
                    if (it != dist.end() && it->second <= d + 1) continue;
                    dist[key] = d + 1;
                    const int h = heuristic(order);
                    if (h == INT_MAX) continue;  // robots never leave their component, so this is a dead state
                    const size_t nf = d + 1 + h;
                    if (nf >= buckets.size()) buckets.resize(nf + 1);
                    buckets[nf].push_back(std::move(order));
                }
            }
        }
        if (thisFieldResult < 0) throw std::logic_error("region has no solution");
        allFieldsResult *= thisFieldResult;
    }
    return allFieldsResult;
}

} // namespace solution
