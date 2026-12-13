#pragma once

#include <bits/stdc++.h>

using namespace std;

namespace solution {

using Input = std::vector<std::string>;
using Answer = std::int64_t;

inline Input parse(const std::vector<std::string> &lines) {
    return lines;
}

static constexpr string DIRS = "TDLR";
using Trace = std::array<bool, DIRS.size()>;

static constexpr int DI[] = {-1, +1, 0, 0};
static constexpr int DJ[] = {0, 0, -1, +1};
static constexpr int NDIR = 4;

static inline auto reverseDir(int k) {
    return (k / 2) * 2 + (1 - (k % 2));
}

using pii = pair<int, int>;

static const std::map<char, Trace> symbolToTrace = {
    {'|', {1, 1, 0, 0}},
    {'-', {0, 0, 1, 1}},
    {'F', {0, 1, 0, 1}},
    {'7', {0, 1, 1, 0}},
    {'L', {1, 0, 0, 1}},
    {'J', {1, 0, 1, 0}},
};
static const std::map<Trace, char> traceToSymbol = {
    {{1, 1, 0, 0}, '|'},
    {{0, 0, 1, 1}, '-'},
    {{0, 1, 0, 1}, 'F'},
    {{0, 1, 1, 0}, '7'},
    {{1, 0, 0, 1}, 'L'},
    {{1, 0, 1, 0}, 'J'},
};

static const std::map<char, int64_t> symbolToTime = {
    {'|', 2},
    {'-', 3},
    {'F', 5},
    {'7', 7},
    {'L', 11},
    {'J', 13},
};
static const std::map<Trace, int64_t> traceToTime = {
    {{1, 1, 0, 0}, 2},
    {{0, 0, 1, 1}, 3},
    {{0, 1, 0, 1}, 5},
    {{0, 1, 1, 0}, 7},
    {{1, 0, 0, 1}, 11},
    {{1, 0, 1, 0}, 13},
};

static inline auto isGoodPoint(const Input &field, const pii &p) {
    const int n = field.size();
    const int m = field[0].size();
    return p.first >= 0 && p.first < n && p.second >= 0 && p.second < m && field[p.first][p.second] != '#';
}

static auto inline calculateTime(const Input &field) {
    const int n = field.size();
    const int m = field[0].size();
    int64_t res = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] == '#' || field[i][j] == '.') continue;
            res += symbolToTime.at(field[i][j]) * (1 + i * 1 + j * 1000);
        }
    }
    return res;
}

static inline auto fillSimpleTraces(Input field) {
    const int n = field.size();
    const int m = field[0].size();

    bool hasUpdates = true;

    auto addNewTrace = [&field, &hasUpdates](int i, int j, Trace newTrace) {
        if (!traceToSymbol.count(newTrace)) {
            throw std::logic_error("Bad trace");
        }
        field[i][j] = traceToSymbol.at(newTrace);
        hasUpdates = true;
    };

    while (hasUpdates) {
        hasUpdates = false;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (field[i][j] != '.') {
                    continue;
                }
                array<bool, NDIR> isConnected{false, false, false, false};
                array<bool, NDIR> isFree{false, false, false, false};
                for (int k = 0; k < NDIR; ++k) {
                    pii p{i + DI[k], j + DJ[k]};
                    if (!isGoodPoint(field, p)) continue;

                    const char &neighborTrace = field[p.first][p.second];

                    if (neighborTrace == '.') {
                        isFree[k] = true;
                        continue;
                    }

                    if (!symbolToTrace.count(neighborTrace)) {
                        cout << field.size() << " x " << field[0].size() << endl;
                        cout << n << " x " << m << endl;
                        throw std::logic_error("Unknown symbol: " + to_string((int) neighborTrace) +
                                               ": " + to_string(p.first) +
                                               "," + to_string(p.second));
                    }
                    auto trace = symbolToTrace.at(neighborTrace);
                    auto dirToCurrent = reverseDir(k);
                    isConnected[k] = trace[dirToCurrent];
                }

                auto nConnections = ranges::count(isConnected, true);
                if (nConnections > 2) {
                    throw std::logic_error("too many connections");
                }
                auto nFree = ranges::count(isFree, true);

                // Conditions for establishing connections (<=4, since we have to get to that trace somehow):
                if (nConnections == 2 || (nConnections + nFree == 2)) {
                    Trace newTrace;
                    if (nConnections == 2) {
                        newTrace = isConnected;
                    } else {
                        for (int k = 0; k < NDIR; ++k) {
                            assert(!isConnected[k] || !isFree[k]);
                            newTrace[k] = isConnected[k] || isFree[k];
                        }
                    }
                    addNewTrace(i, j, newTrace);
                }
            }
        }
    }
    return field;
}

inline Answer star1(Input field) {
    field = fillSimpleTraces(field);
    return calculateTime(field);
}

// Shapes the tile at (i,j) can still take, given its neighbours' symbols.
static inline auto possibleShapes(const Input &field, int i, int j) {
    vector<Trace> res;
    for (const auto &[symbol, trace] : symbolToTrace) {
        bool ok = true;
        for (int k = 0; k < NDIR && ok; ++k) {
            const pii q{i + DI[k], j + DJ[k]};
            const bool good = isGoodPoint(field, q);
            const char neighbor = good ? field[q.first][q.second] : '#';
            const bool pointsBack = good && neighbor != '.' && symbolToTrace.at(neighbor)[reverseDir(k)];
            if (trace[k]) {
                ok = good && (neighbor == '.' || pointsBack);
            } else {
                ok = !pointsBack;
            }
        }
        if (ok) res.push_back(trace);
    }
    return res;
}

// Returns false if some closed loop of known tiles is shorter than the whole board.
static inline bool noPrematureLoop(const Input &field, int totalTraces) {
    const int n = field.size();
    const int m = field[0].size();
    vector<vector<bool>> seen(n, vector<bool>(m, false));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] == '#' || field[i][j] == '.' || seen[i][j]) continue;

            pii cur{i, j};
            int from = -1;
            int len = 0;
            while (true) {
                seen[cur.first][cur.second] = true;
                ++len;
                const auto trace = symbolToTrace.at(field[cur.first][cur.second]);
                int out = -1;
                for (int k = 0; k < NDIR; ++k) {
                    if (trace[k] && k != from) {
                        out = k;
                        if (from == -1) break;
                    }
                }
                const pii next{cur.first + DI[out], cur.second + DJ[out]};
                if (!isGoodPoint(field, next)) break;
                if (next == pii{i, j}) {
                    if (len != totalTraces) return false;
                    break;
                }
                if (field[next.first][next.second] == '.' || seen[next.first][next.second]) break;
                from = reverseDir(out);
                cur = next;
            }
        }
    }
    return true;
}

// Propagates forced traces, then branches on the damaged tile with the fewest options.
static inline bool repair(Input &field, int totalTraces) {
    try {
        field = fillSimpleTraces(field);
    } catch (const std::logic_error &) {
        return false;
    }

    const int n = field.size();
    const int m = field[0].size();
    int bestI = -1, bestJ = -1;
    size_t bestCount = SIZE_MAX;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            if (field[i][j] == '#') continue;
            const auto shapes = possibleShapes(field, i, j);
            if (shapes.empty()) return false;
            if (field[i][j] == '.' && shapes.size() < bestCount) {
                bestCount = shapes.size();
                bestI = i;
                bestJ = j;
            }
        }
    }
    if (!noPrematureLoop(field, totalTraces)) return false;
    if (bestI == -1) return true;

    for (const auto &shape : possibleShapes(field, bestI, bestJ)) {
        Input candidate = field;
        candidate[bestI][bestJ] = traceToSymbol.at(shape);
        if (repair(candidate, totalTraces)) {
            field = std::move(candidate);
            return true;
        }
    }
    return false;
}

inline Answer star2(Input field) {
    int totalTraces = 0;
    for (const auto &row : field) {
        totalTraces += std::count_if(row.begin(), row.end(), [](char c) { return c != '#'; });
    }
    if (!repair(field, totalTraces)) {
        throw std::logic_error("cycle not found");
    }
    return calculateTime(field);
}

} // namespace solution
