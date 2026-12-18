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
    size_t pos = 0;
    const auto line = [&](size_t i) -> const std::string & {
        if (i >= lines.size()) throw std::invalid_argument("Unexpected end of input");
        return lines[i];
    };
    // Reads a field starting at pos and skips the blank line that follows it.
    const auto readField = [&] {
        Field field;
        for (; pos < lines.size() && !lines[pos].empty(); ++pos) field.push_back(lines[pos]);
        ++pos;
        return field;
    };
    while (pos < lines.size()) {
        if (lines[pos].empty()) {
            ++pos;
            continue;
        }
        std::istringstream is{lines[pos]};
        std::string keyword, quoted;
        is >> keyword >> quoted;
        if (keyword != "Room" || quoted.size() != 4 || quoted[0] != '"' || quoted[2] != '"' || quoted[3] != ':') {
            throw std::invalid_argument("Bad room header: '" + lines[pos] + "'");
        }
        if (!line(pos + 1).empty()) throw std::invalid_argument("Expected blank line after room header");
        pos += 2;
        Room room{.name = quoted[1], .fieldRecursive = readField(), .fieldMundane = readField()};
        if (room.fieldRecursive.empty() || room.fieldRecursive.size() != room.fieldMundane.size()) {
            throw std::invalid_argument(std::string("Bad fields for room '") + room.name + "'");
        }
        const auto n = room.fieldRecursive.size();
        const auto isSquare = [n](const Field &f) { return std::ranges::all_of(f, [n](const auto &row) { return row.size() == n; }); };
        if (!isSquare(room.fieldRecursive) || !isSquare(room.fieldMundane) ||
            (!rooms.empty() && rooms.front().fieldRecursive.size() != n)) {
            throw std::invalid_argument(std::string("Fields of room '") + room.name + "' must be n x n with the same n for every room");
        }
        rooms.push_back(std::move(room));
    }
    if (rooms.empty()) throw std::invalid_argument("No rooms in input");
    return rooms;
}

// TDLR
static constexpr int NDIR = 4;
enum class Dir { UP = 0, DOWN, LEFT, RIGHT };
static constexpr int DI[NDIR] = {-1, +1, 0, 0};
static constexpr int DJ[NDIR] = {0, 0, -1, +1};

static constexpr int64_t kUnreachable = LLONG_MAX;

inline bool isGoodPoint(const Field &field, const std::pair<int, int> &p) {
    return p.first >= 0 && p.second >= 0 &&
        p.first < static_cast<int>(field.size()) && p.second < static_cast<int>(field[0].size()) &&
        field[p.first][p.second] != '#';
}

// Border cells of a room, in coordinates local to that room's square of side fieldSize,
// and the shortest distances between them (flat ports.size() x ports.size() matrix).
struct Node {
    vpii ports;
    std::vector<int64_t> dist_;

    [[nodiscard]] size_t size() const { return ports.size(); }
    [[nodiscard]] int64_t &dist(size_t a, size_t b) { return dist_[a * size() + b]; }
    [[nodiscard]] int64_t dist(size_t a, size_t b) const { return dist_[a * size() + b]; }
    void resize(size_t nPorts) {
        ports.resize(nPorts);
        dist_.assign(nPorts * nPorts, kUnreachable);
    }
};

inline Dir portToDir(const int64_t fieldSize, const pii &p) {
    using enum Dir;
    if (p.first == 0) return UP;
    if (p.first == fieldSize - 1) return DOWN;
    if (p.second == 0) return LEFT;
    assert(p.second == fieldSize - 1);
    return RIGHT;
}

inline Node mundaneNode(const Field &fieldMundane) {
    Node node;
    const auto n = fieldMundane.size();
    for (auto [i, j] : std::views::cartesian_product(std::views::iota(size_t{0}, n), std::views::iota(size_t{0}, n))) {
        if ((i == 0 || j == 0 || i == n - 1 || j == n - 1) && fieldMundane[i][j] == '.') {
            node.ports.emplace_back(i, j);
        }
    }
    // Corner ports would make the composed graph ambiguous; the inputs have none.
    const auto last = static_cast<int64_t>(n) - 1;
    for (const auto &p : node.ports) {
        if ((p.first == 0 || p.first == last) && (p.second == 0 || p.second == last)) {
            throw std::invalid_argument("Corner ports are not supported");
        }
    }

    const auto P = node.size();
    node.resize(P);
    std::vector<int64_t> d(n * n);
    for (size_t i = 0; i < P; ++i) {
        std::queue<pii> q;
        q.push(node.ports[i]);
        std::ranges::fill(d, kUnreachable);
        d[node.ports[i].first * n + node.ports[i].second] = 0;

        while (!q.empty()) {
            auto v = q.front();
            q.pop();
            for (int k = 0; k < NDIR; ++k) {
                pii to{v.first + DI[k], v.second + DJ[k]};
                if (!isGoodPoint(fieldMundane, to)) continue;
                if (d[to.first * n + to.second] != kUnreachable) continue;
                q.push(to);
                d[to.first * n + to.second] = d[v.first * n + v.second] + 1;
            }
        }

        for (size_t j = 0; j < P; ++j) {
            node.dist(i, j) = d[node.ports[j].first * n + node.ports[j].second];
        }
    }
    return node;
}

// Reusable buffers for composing one room out of its n x n sub-rooms.
struct Scratch {
    using Edge = std::pair<int, int64_t>;
    using QItem = std::pair<int64_t, int>;
    std::vector<int> base, cellRoom;
    std::vector<std::vector<Edge>> adj;
    std::vector<int64_t> d;
    std::priority_queue<QItem, std::vector<QItem>, std::greater<>> pq;

    void dijkstra(int source, int vertices) {
        std::ranges::fill(d | std::views::take(vertices), kUnreachable);
        d[source] = 0;
        pq.emplace(0, source);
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
    }
};

// A port that reaches no other port can only be entered and left the same way:
// useless for any shortest path one level up, so drop it (keeps port counts flat).
inline Node pruneDeadPorts(Node node) {
    const auto P = node.size();
    std::vector<size_t> keep;
    for (size_t a = 0; a < P; ++a) {
        if (std::ranges::any_of(std::views::iota(size_t{0}, P), [&](size_t b) { return a != b && node.dist(a, b) != kUnreachable; })) {
            keep.push_back(a);
        }
    }
    if (keep.size() == P) return node;

    Node pruned;
    pruned.resize(keep.size());
    for (size_t a = 0; a < keep.size(); ++a) {
        pruned.ports[a] = node.ports[keep[a]];
        for (size_t b = 0; b < keep.size(); ++b) pruned.dist(a, b) = node.dist(keep[a], keep[b]);
    }
    return pruned;
}

// Composes the node of a room whose n x n cells are given by roomIndex(fieldRecursive),
// each cell being a square of side fieldSize described by nodes[...].
template <class RoomIndex>
Node buildRoomNode(const Field &fieldRecursive, const std::vector<Node> &nodes, const int n, const int64_t fieldSize,
                   RoomIndex roomIndex, Scratch &s) {
    using enum Dir;
    const int cells = n * n;
    auto &base = s.base;
    auto &cellRoom = s.cellRoom;
    auto &adj = s.adj;
    auto &d = s.d;

    // Dense ids: node id = base[cell] + port index within that subroom.
    base[0] = 0;
    for (int c = 0; c < cells; ++c) {
        cellRoom[c] = roomIndex(fieldRecursive[c / n][c % n]);
        base[c + 1] = base[c] + static_cast<int>(nodes[cellRoom[c]].size());
    }
    const int N = base[cells];
    if (static_cast<int>(adj.size()) < N) adj.resize(N);
    if (static_cast<int>(d.size()) < N) d.resize(N);
    for (int v = 0; v < N; ++v) adj[v].clear();

    std::vector<std::pair<pii, int>> newPorts;  // global position, node id
    for (int c = 0; c < cells; ++c) {
        const int iS = c / n, jS = c % n;
        const Node &sub = nodes[cellRoom[c]];
        const int P = static_cast<int>(sub.size());
        for (int a = 0; a < P; ++a) {
            for (int b = 0; b < P; ++b) {
                const auto w = sub.dist(a, b);
                if (a != b && w != kUnreachable) adj[base[c] + a].emplace_back(base[c] + b, w);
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
                adj[base[c] + a].emplace_back(base[cN] + static_cast<int>(it - np.begin()), 1);
            }
        }
    }
    std::ranges::sort(newPorts);

    const int NP = static_cast<int>(newPorts.size());
    Node out;
    out.resize(NP);
    for (int k = 0; k < NP; ++k) out.ports[k] = newPorts[k].first;
    for (int src = 0; src < NP; ++src) {
        s.dijkstra(newPorts[src].second, N);
        for (int t = 0; t < NP; ++t) out.dist(src, t) = d[newPorts[t].second];
    }
    return out;
}

inline Answer star1(const Input &rooms) {
    using enum Dir;
    const int n = static_cast<int>(rooms.front().fieldMundane.size());
    std::array<int, 256> nameToRoomIndex;
    nameToRoomIndex.fill(-1);
    for (size_t r = 0; r < rooms.size(); ++r) {
        nameToRoomIndex[static_cast<unsigned char>(rooms[r].name)] = static_cast<int>(r);
    }

    std::vector<Node> nodes;
    for (const auto &room : rooms) nodes.push_back(mundaneNode(room.fieldMundane));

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

    Scratch scratch;
    scratch.base.resize(n * n + 1);
    scratch.cellRoom.resize(n * n);

    int64_t fieldSize = n;
    for (int level = 0; level < LEVELS; ++level) {
        std::vector<Node> newNodes(rooms.size());
        for (size_t r = 0; r < rooms.size(); ++r) {
            if (!needed[level][r]) continue;
            newNodes[r] = pruneDeadPorts(buildRoomNode(rooms[r].fieldRecursive, nodes, n, fieldSize, roomIndex, scratch));
        }
        fieldSize *= n;
        nodes = std::move(newNodes);
    }

    const Node &node = nodes[target];
    const size_t P = node.size();
    int64_t res = kUnreachable;
    for (size_t a = 0; a < P; ++a) {
        if (portToDir(fieldSize, node.ports[a]) != LEFT) continue;
        for (size_t b = 0; b < P; ++b) {
            if (portToDir(fieldSize, node.ports[b]) != RIGHT) continue;
            res = std::min(res, node.dist(a, b));
        }
    }
    return res;
}

} // namespace solution
