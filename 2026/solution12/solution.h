#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace solution {

using pii = std::pair<int64_t, int64_t>;
using vpii = std::vector<pii>;
using Field = std::vector<std::string>;
using Answer = std::int64_t;
struct Room {
    char name;
    Field fieldRecursive;
    Field fieldMundane;
};
using Input = std::vector<Room>;

inline Input parse(const std::vector<std::string> &lines) {
    Input rooms;
    auto readField = [&lines](size_t start) {
        Field field;
        for (size_t i = start; i < lines.size() && !lines[i].empty(); ++i) {
            field.push_back(lines[i]);
        }
        return field;
    };
    for (size_t i = 0; i < lines.size(); ++i) {
        std::istringstream is{lines[i]};
        std::string tmp;
        is >> tmp;
        assert(tmp == "Room");
        is >> tmp;
        assert(tmp.back() == ':');
        tmp.pop_back();
        assert(tmp.front() == '"' && tmp.back() == '"');
        tmp = tmp.substr(1, tmp.size() - 2);
        Room room;
        assert(tmp.size() == 1);
        room.name = tmp[0];
        assert(lines[i + 1].empty());
        room.fieldRecursive = readField(i + 2);
        room.fieldMundane = readField(i + 2 + room.fieldRecursive.size() + 1);
        assert(room.fieldRecursive.size() == room.fieldMundane.size());
        rooms.push_back(room);
        i = i + 2 + room.fieldRecursive.size() + 1 + room.fieldMundane.size() + 1;
    }
    return rooms;
}

// TDLR
static constexpr int NDIR = 4;
enum class Dir { UP = 0, DOWN, LEFT, RIGHT };
using enum Dir;
static constexpr int DI[NDIR] = {-1, +1, 0, 0};
static constexpr int DJ[NDIR] = {0, 0, -1, +1};

static bool isGoodPoint(const Field &field, const std::pair<int, int> &p) {
    return p.first >= 0 && p.second >= 0 &&
        p.first < static_cast<int>(field.size()) && p.second < static_cast<int>(field[0].size()) &&
        field[p.first][p.second] != '#';
}

static auto portsAndDistances(const Field &fieldMundane) {
    vpii ports;
    const auto n = fieldMundane.size();
    for (auto [i, j] : std::views::cartesian_product(std::views::iota(size_t{0}, n), std::views::iota(size_t{0}, n))) {
        if ((i == 0 || j == 0 || i == n - 1 || j == n - 1) && fieldMundane[i][j] == '.') {
            ports.emplace_back(i, j);
        }
    }

    const auto P = ports.size();
    // port to port distance
    std::vector<std::vector<int64_t>> portsDistance(P, std::vector<int64_t>(P, LLONG_MAX));
    for (size_t i = 0; i < P; ++i) {
        std::queue<pii> q;
        q.push(ports[i]);
        std::vector<std::vector<int64_t>> d(n, std::vector<int64_t>(n, LLONG_MAX));
        d[ports[i].first][ports[i].second] = 0;

        while (!q.empty()) {
            auto v = q.front();
            q.pop();
            for (int k = 0; k < NDIR; ++k) {
                pii to{v.first + DI[k], v.second + DJ[k]};
                if (!isGoodPoint(fieldMundane, to)) continue;
                if (d[to.first][to.second] != LLONG_MAX) continue;
                q.push(to);
                d[to.first][to.second] = d[v.first][v.second] + 1;
            }
        }

        for (size_t j = 0; j < P; ++j) {
            portsDistance[i][j] = d[ports[j].first][ports[j].second];
        }
    }
    return std::make_tuple(ports, portsDistance);
}

inline Answer star1(const Input &rooms) {
    const int n = rooms.front().fieldMundane.size();
    std::array<int, 256> nameToRoomIndex;
    nameToRoomIndex.fill(-1);
    for (size_t r = 0; r < rooms.size(); ++r) {
        nameToRoomIndex[static_cast<unsigned char>(rooms[r].name)] = r;
    }

    // Ports of a node are given in coordinates local to that node's square of side fieldSize;
    // dist is a flat ports.size() x ports.size() matrix (LLONG_MAX = unreachable).
    struct Node {
        vpii ports;
        std::vector<int64_t> dist;
    };

    static constexpr auto portToDir = [](const int64_t fieldSize, const pii &p) {
        if (p.first == 0) return UP;
        if (p.first == fieldSize - 1) return DOWN;
        if (p.second == 0) return LEFT;
        assert(p.second == fieldSize - 1);
        return RIGHT;
    };

    std::vector<Node> nodes(rooms.size());
    for (size_t r = 0; r < rooms.size(); ++r) {
        auto [ports, pd] = portsAndDistances(rooms[r].fieldMundane);
        // Corner ports would make the composed graph ambiguous; the inputs have none.
        for (const auto &p : ports) {
            assert(!((p.first == 0 || p.first == n - 1) && (p.second == 0 || p.second == n - 1)));
        }
        const auto P = ports.size();
        nodes[r].ports = ports;
        nodes[r].dist.resize(P * P);
        for (size_t i = 0; i < P; ++i)
            for (size_t j = 0; j < P; ++j) nodes[r].dist[i * P + j] = pd[i][j];
    }

    constexpr int LEVELS = 9;
    const auto roomIndex = [&nameToRoomIndex](char c) {
        const int r = nameToRoomIndex[static_cast<unsigned char>(c)];
        if (r < 0) throw std::invalid_argument(std::string("Unknown room: '") + c + "'");
        return r;
    };
    const int target = roomIndex('T');

    // needed[L] = rooms whose node must be built at level L (only 'T' at the last level).
    std::vector<std::vector<char>> needed(LEVELS, std::vector<char>(rooms.size(), 0));
    needed[LEVELS - 1][target] = 1;
    for (int L = LEVELS - 1; L > 0; --L) {
        for (size_t r = 0; r < rooms.size(); ++r) {
            if (!needed[L][r]) continue;
            for (const auto &row : rooms[r].fieldRecursive)
                for (char c : row) needed[L - 1][roomIndex(c)] = 1;
        }
    }

    const int cells = n * n;
    std::vector<int> base(cells + 1), cellRoom(cells);
    std::vector<std::vector<std::pair<int, int64_t>>> adj;
    std::vector<int64_t> d;
    using QItem = std::pair<int64_t, int>;
    std::priority_queue<QItem, std::vector<QItem>, std::greater<>> pq;

    int64_t fieldSize = n;
    for (int level = 0; level < LEVELS; ++level) {
        std::vector<Node> newNodes(rooms.size());
        const int64_t newFieldSize = fieldSize * n;

        for (size_t r = 0; r < rooms.size(); ++r) {
            if (!needed[level][r]) continue;
            const auto &fieldRecursive = rooms[r].fieldRecursive;

            // Dense ids: node id = base[cell] + port index within that subroom.
            base[0] = 0;
            for (int c = 0; c < cells; ++c) {
                cellRoom[c] = roomIndex(fieldRecursive[c / n][c % n]);
                base[c + 1] = base[c] + nodes[cellRoom[c]].ports.size();
            }
            const int N = base[cells];
            if (static_cast<int>(adj.size()) < N) adj.resize(N);
            for (int v = 0; v < N; ++v) adj[v].clear();

            std::vector<std::pair<pii, int>> newPorts; // global position, node id
            for (int c = 0; c < cells; ++c) {
                const int iS = c / n, jS = c % n;
                const Node &sub = nodes[cellRoom[c]];
                const int P = sub.ports.size();
                for (int a = 0; a < P; ++a) {
                    for (int b = 0; b < P; ++b) {
                        const auto w = sub.dist[a * P + b];
                        if (a != b && w != LLONG_MAX) adj[base[c] + a].emplace_back(base[c] + b, w);
                    }
                    const auto &p = sub.ports[a];
                    const auto dir = portToDir(fieldSize, p);
                    const int iN = iS + DI[std::to_underlying(dir)], jN = jS + DJ[std::to_underlying(dir)];
                    if (iN < 0 || jN < 0 || iN >= n || jN >= n) {
                        newPorts.push_back({{iS * fieldSize + p.first, jS * fieldSize + p.second}, base[c] + a});
                        continue;
                    }
                    // Local coordinates of the cell just across the boundary, inside the neighbour.
                    pii q = p;
                    if (dir == UP) q.first = fieldSize - 1;
                    else if (dir == DOWN) q.first = 0;
                    else if (dir == LEFT) q.second = fieldSize - 1;
                    else q.second = 0;
                    const int cN = iN * n + jN;
                    const auto &np = nodes[cellRoom[cN]].ports;
                    if (const auto it = std::ranges::find(np, q); it != np.end()) {
                        adj[base[c] + a].emplace_back(base[cN] + (it - np.begin()), 1);
                    }
                }
            }
            std::ranges::sort(newPorts);

            const int NP = newPorts.size();
            Node &out = newNodes[r];
            out.ports.resize(NP);
            out.dist.assign(NP * NP, LLONG_MAX);
            for (int k = 0; k < NP; ++k) out.ports[k] = newPorts[k].first;

            d.assign(N, LLONG_MAX);
            for (int s = 0; s < NP; ++s) {
                std::ranges::fill(d | std::views::take(N), LLONG_MAX);
                d[newPorts[s].second] = 0;
                pq.emplace(0, newPorts[s].second);
                while (!pq.empty()) {
                    const auto [dv, v] = pq.top();
                    pq.pop();
                    if (dv != d[v]) continue;
                    for (const auto &[to, w] : adj[v]) {
                        if (dv + w < d[to]) {
                            d[to] = dv + w;
                            pq.emplace(d[to], to);
                        }
                    }
                }
                for (int t = 0; t < NP; ++t) out.dist[s * NP + t] = d[newPorts[t].second];
            }

            // A port that reaches no other port can only be entered and left the same way:
            // useless for any shortest path one level up, so drop it (keeps port counts flat).
            std::vector<int> keep;
            for (int a = 0; a < NP; ++a) {
                if (std::ranges::any_of(std::views::iota(0, NP), [&](int b) { return a != b && out.dist[a * NP + b] != LLONG_MAX; })) {
                    keep.push_back(a);
                }
            }
            if (static_cast<int>(keep.size()) != NP) {
                const int K = keep.size();
                Node pruned;
                pruned.ports.resize(K);
                pruned.dist.resize(K * K);
                for (int a = 0; a < K; ++a) {
                    pruned.ports[a] = out.ports[keep[a]];
                    for (int b = 0; b < K; ++b) pruned.dist[a * K + b] = out.dist[keep[a] * NP + keep[b]];
                }
                out = std::move(pruned);
            }
        }
        fieldSize = newFieldSize;
        nodes = std::move(newNodes);
    }

    const Node &node = nodes[target];
    const int P = node.ports.size();
    int64_t res = LLONG_MAX;
    for (int a = 0; a < P; ++a) {
        if (portToDir(fieldSize, node.ports[a]) != LEFT) continue;
        for (int b = 0; b < P; ++b) {
            if (portToDir(fieldSize, node.ports[b]) != RIGHT) continue;
            res = std::min(res, node.dist[a * P + b]);
        }
    }
    return res;
}

} // namespace solution
