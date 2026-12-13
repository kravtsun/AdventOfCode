#pragma once

#include <bits/stdc++.h>

using namespace std;

namespace solution {

using pii = pair<int64_t, int64_t>;
using vpii = vector<pii>;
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
        for (size_t i = start; !lines[i].empty(); ++i) {
            field.push_back(lines[i]);
        }
        return field;
    };
    for (size_t i = 0; i < lines.size(); ++i) {
        istringstream is{lines[i]};
        string tmp;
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
enum {UP = 0, DOWN, LEFT, RIGHT};
static constexpr int oppositeDir(int dir) { return (dir / 2) * 2 + (1 - dir % 2); }
static_assert(oppositeDir(UP) == DOWN);
static_assert(oppositeDir(DOWN) == UP);
static_assert(oppositeDir(LEFT) == RIGHT);
static_assert(oppositeDir(RIGHT) == LEFT);
static constexpr int DI[NDIR] = {-1, +1, 0, 0};
static constexpr int DJ[NDIR] = {0, 0, -1, +1};

static bool isGoodPoint(const Field &field, const pair<int, int> &p) {
    return p.first >= 0 && p.second >= 0 &&
        p.first < field.size() && p.second < field[0].size() &&
        field[p.first][p.second] != '#';
}

static auto portsAndDistances(const Field &fieldMundane) {
    vpii ports;
    const auto n = fieldMundane.size();
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if ((i == 0 || j == 0 || i == n - 1 || j == n - 1) && fieldMundane[i][j] == '.') {
                ports.emplace_back(i, j);
            }
        }
    }

    const auto P = ports.size();
    // port to port distance
    vector<vector<int64_t>> portsDistance(P, vector<int64_t>(P, LLONG_MAX));
    for (int i = 0; i < P; ++i) {
        queue<pii> q;
        q.push(ports[i]);
        vector<vector<int64_t>> d(n, vector<int64_t>(n, LLONG_MAX));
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

        for (int j = 0; j < P; ++j) {
            portsDistance[i][j] = d[ports[j].first][ports[j].second];
        }
    }
    return make_tuple(ports, portsDistance);
}

inline Answer star1(const Input &rooms) {
    const int n = rooms.front().fieldMundane.size();
    map<char, size_t> nameToRoomIndex;

    for (size_t r = 0; r < rooms.size(); ++r) {
        nameToRoomIndex[rooms[r].name] = r;
    }

    struct Node {
        vpii ports;
        vector<vector<int64_t>> portsDistance; // ports.size() x ports.size()
    };

    vector<Node> nodes(rooms.size());
    for (int r = 0; r < rooms.size(); ++r) {
        auto [portsVector, portsDistance] = portsAndDistances(rooms[r].fieldMundane);
        assert(portsDistance.size() == portsVector.size() && portsDistance[0].size() == portsVector.size());
        nodes[r] = Node{portsVector, portsDistance};
    }

    static constexpr auto portToDir = [](const int64_t fieldSize, const pii &p) {
        assert(p.first == 0 || p.second == 0 || p.first == fieldSize - 1 || p.second == fieldSize - 1);
        if (p.first == 0) {
            return UP;
        } else if (p.first == fieldSize - 1) {
            return DOWN;
        } else if (p.second == 0) {
            return LEFT;
        } else if (p.second == fieldSize - 1) {
            return RIGHT;
        } else {
            assert(false);
        }
    };

    auto leftToRightDistance = [&nodes, &rooms, &nameToRoomIndex](int64_t fieldSize)
    {
        const auto r = nameToRoomIndex.at('T');
        const auto &room = rooms[r];

        assert(room.name == 'T');
        const auto &node = nodes[r];
        const auto &ports = node.ports;

        int64_t res = LLONG_MAX;

        for (int ip1 = 0; ip1 < ports.size(); ++ip1) {
            const auto &p1 = ports[ip1];
            if (portToDir(fieldSize, p1) != LEFT) continue;
            for (int ip2 = 0; ip2 < ports.size(); ++ip2) {
                const auto &p2 = ports[ip2];
                if (portToDir(fieldSize, p2) != RIGHT) continue;
                if (nodes[r].portsDistance[ip1][ip2] != LLONG_MAX) {
                    res = min(res, nodes[r].portsDistance[ip1][ip2]);
                }
            }
        }
        return res;
    };

    using Index = pii;

    int64_t fieldSize = n;
    for (int level = 0; level < 9; ++level) {
        vector<Node> newNodes(rooms.size());

        const int64_t newFieldSize = fieldSize * n;
        const auto isNewPort = [newFieldSize](Index p) {
            const auto [i, j] = p;
            return i == 0 || i == newFieldSize - 1 || j == 0 || j == newFieldSize - 1;
        };

        const auto portIndex = [fieldSize](int iSubroom, int jSubroom, const pii &p) -> Index {
//            return (iSubroom * fieldSize + p.first) * newFieldSize + (jSubroom * fieldSize + p.second);
            return {iSubroom * fieldSize + p.first, jSubroom * fieldSize + p.second};
        };

        for (int r = 0; r < rooms.size(); ++r) {
            const auto &fieldRecursive = rooms[r].fieldRecursive;
            assert(rooms[r].fieldRecursive.size() == n && rooms[r].fieldRecursive[0].size() == n);
            map<Index, vector<pair<Index, int64_t>>> g;
            for (int iSubroom = 0; iSubroom < n; ++iSubroom) {
                for (int jSubroom = 0; jSubroom < n; ++jSubroom) {
                    const auto &subroomName = fieldRecursive[iSubroom][jSubroom];
                    const auto subroomIndex = nameToRoomIndex.at(subroomName);
                    const Room &subroom = rooms[subroomIndex];
                    const Node &subNode = nodes[subroomIndex];

                    for (int ip1 = 0; ip1 < subNode.ports.size(); ++ip1) {
                        const auto &p1 = subNode.ports[ip1];
                        const auto p1Index = portIndex(iSubroom, jSubroom, p1);
                        for (int ip2 = ip1 + 1; ip2 < subNode.ports.size(); ++ip2) {
                            const auto p2 = subNode.ports[ip2];
                            const auto p2Index = portIndex(iSubroom, jSubroom, p2);
                            const auto distance = subNode.portsDistance[ip1][ip2];
                            if (distance == LLONG_MAX) continue;
                            g[p1Index].emplace_back(p2Index, distance);
                            g[p2Index].emplace_back(p1Index, distance);
                        }
                    }

                    for (const auto &p1 : subNode.ports) {
                        const auto p1Index = portIndex(iSubroom, jSubroom, p1);
                        const auto p1i = iSubroom * fieldSize + p1.first;
                        const auto p1j = jSubroom * fieldSize + p1.second;
                        const auto p1Dir = portToDir(fieldSize, p1);

                        pii p{p1i + DI[p1Dir], p1j + DJ[p1Dir]};
                        if (p.first >= 0 && p.second >= 0 && p.first < newFieldSize && p.second < newFieldSize) {
                            g[p1Index].emplace_back(p, 1);
                            g[p].emplace_back(p1Index, 1);
                        }
                    }
                }
            }

            vector<Index> newPorts;

            for (const auto &[from, tos] : g) {
                assert(!tos.empty());
                if (isNewPort(from)) {
                    newPorts.push_back(from);
                }
            }
            vector<vector<int64_t>> newPortsDistance(newPorts.size(), vector<int64_t>(newPorts.size(), LLONG_MAX));

            for (int p1 = 0; p1 < newPorts.size(); ++p1) {
//                const auto &[p1i, p1j] = newPorts[p1];
//                assert(isNewPort(p1i, p1j));
//                const auto p1Index = p1i * newFieldSize + p1j;
                const auto p1Index = newPorts[p1];
                map<Index, int64_t> d;
                d[p1Index] = 0;
                set<pair<int64_t, Index>> q; // distance, node
                q.emplace(0, p1Index);

                while (!q.empty()) {
                    auto [distance, v] = *q.begin();
                    q.erase(q.begin());
                    assert(d[v] == distance);
                    if (g.count(v)) {
                        for (auto [to, toDistance] : g[v]) {
                            if (d.count(to) == 0 || d[v] + toDistance < d[to]) {
                                q.erase(make_pair(d[to], to));
                                d[to] = d[v] + toDistance;
                                q.emplace(d[to], to);
                            }
                        }
                    }
                }
                for (int p2 = 0; p2 < newPorts.size(); ++p2) {
//                    const auto [iTo, jTo] = newPorts[p2];
                    const auto toIndex = newPorts[p2];
                    if (d.count(toIndex)) {
                        newPortsDistance[p1][p2] = d.at(toIndex);
                    }
                }
            }
            newNodes[r] = Node{newPorts, newPortsDistance};
        }
        fieldSize = newFieldSize;
        nodes = newNodes;
    }

    return leftToRightDistance(fieldSize);
}

} // namespace solution
