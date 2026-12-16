#pragma once

#include <bits/stdc++.h>

using namespace std;

namespace solution {

static constexpr int DI[] = {-1, +1, 0, 0};
static constexpr int DJ[] = {0, 0, -1, +1};
static constexpr int NDIR = 4;

using Field = std::vector<string>;
using Input = std::vector<Field>;
using Answer = std::int64_t;
using pii = pair<int, int>;

static inline auto isGoodPoint(const Field &field, const pii &p) {
    const int n = field.size();
    const int m = field[0].size();
    return p.first >= 0 && p.first < n && p.second >= 0 && p.second < m && field[p.first][p.second] != '#';
}

inline Input parse(const std::vector<std::string> &lines) {
    vector<Field> fields;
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
        using pii = pair<int, int>;
        vector<pii> startPositions;
        vector<pii> finishPositions;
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
        vector<vector<int>> d(n, vector<int>(m, INT_MAX));

        for (auto v : startPositions) {
            queue<pii> q;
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

inline Answer star2(const Input &fields) {
    int64_t allFieldsResult = 1;

    auto positionsToState = [](const vector<pii> &positions) {
        string state;
        for (auto p : positions) {
            state += (char)(p.first);
            state += (char)(p.second);
        }
        return state;
    };

    auto stateToPositions = [](const string &state) {
        assert(state.size() % 2 == 0);
        vector<pii> positions;
        for (int i = 0; i < state.size(); i += 2) {
            pii p{(int)state[i], (int)state[i + 1]};
            positions.push_back(p);
        }
        return positions;
    };

    for (const auto &field : fields) {
        const int n = field.size();
        const int m = field[0].size();
        assert(n < 256 && m < 256);
        using pii = pair<int, int>;
        vector<pii> startPositions;
        vector<pii> finishPositions;
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m; ++j) {
                if (field[i][j] == '@') {
                    startPositions.emplace_back(i, j);
                } else if (field[i][j] == 'S') {
                    finishPositions.emplace_back(i, j);
                }
            }
        }

        auto startState = positionsToState(startPositions);
        unordered_map<string, int> d;
        d[startState] = 0;

        queue<string> q;
        q.push(startState);

        int thisFieldResult = 0;

        while (!q.empty()) {
            auto vState = q.front();
            q.pop();
            auto vpositions = stateToPositions(vState);
            if (std::all_of(vpositions.begin(), vpositions.end(), [&field](pii p) {
                return field[p.first][p.second] == 'S';
            })) {
                allFieldsResult *= d[vState];
                break;
            }
            for (int k = 0; k < NDIR; ++k) {
                auto toPositions = vpositions;
                bool allAreShelters = true;
                for (auto &p : toPositions) {
                    if (field[p.first][p.second] == 'S') continue;
                    pii newP{p.first + DI[k], p.second + DJ[k]};
                    if (!isGoodPoint(field, newP)) continue;
                    p = newP;
                    allAreShelters = allAreShelters && field[p.first][p.second] == 'S';
                }

                auto toState = positionsToState(toPositions);
                if (!d.count(toState)) {
                    d[toState] = d[vState] + 1;
                    q.push(toState);
                }
            }
        }
    }
    return allFieldsResult;
}

} // namespace solution
