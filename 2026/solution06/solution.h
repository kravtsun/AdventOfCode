#pragma once

#include <array>
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <format>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace solution {
using Graph = std::map<int, std::vector<int>>;
using Answer = std::int64_t;
using pii = std::pair<int, int>;

inline Graph parse(const std::vector<std::string> &lines) {
    Graph graph;
    for (auto line : lines) {
        for (auto &c : line) {
            if (!std::isdigit(c)) {
                c = ' ';
            }
        }
        std::istringstream iss(line);
        int a;
        iss >> a;
        int b;
        while (iss >> b) {
            graph[a].push_back(b);
            graph[b].push_back(a);
        }
    }
    return graph;
}

static auto BFS(const Graph &graph, int start) {
    std::map<int, int> distance;
    std::queue<int> q;
    q.push(start);
    distance[start] = 0;
    while (!q.empty()) {
        int v = q.front();
        q.pop();

        for (int to : graph.at(v)) {
            if (distance.contains(to)) continue;
            distance[to] = distance[v] + 1;
            q.push(to);
        }
    }
    return distance;
};

static inline auto findCorners(const Graph &graph) {
    std::vector<int> corners;
    for (const auto &[i, neighbors] : graph) {
        if (neighbors.size() == 2) {
            corners.push_back(i);
        }
    }
    return corners;
}

inline auto star1(const Graph &graph) {
    auto corners = findCorners(graph);
    std::vector<std::map<int, int>> cornerToDistances;
    for (auto corner : corners) {
        cornerToDistances.push_back(BFS(graph, corner));
    }

    for (const auto &[i, _] : graph) {
        std::set<int> distanceToCorners;
        for (const auto &distances : cornerToDistances) {
            distanceToCorners.insert(distances.at(i));
        }
        if (distanceToCorners.size() == 1) {
            return i;
        }
    }
    throw std::runtime_error("No center found");
}

inline auto star2(const Graph &graph) {
    // The sample uses its own anchor positions and queries light 7 instead of 2026.
    const bool isSample = !graph.contains(2026);
    const std::array<pii, 3> anchorTargets = isSample ? std::array<pii, 3>{pii{11, 20}, pii{10, 22}, pii{12, 20}}
                                                 : std::array<pii, 3>{pii{47, 30}, pii{29, 59}, pii{56, 35}};
    const int query = isSample ? 7 : 2026;

    const int side = std::llround(std::sqrt((double)graph.size()));
    assert(side * side == (int)graph.size());

    // Corners are the only lights with two wires; take one as the origin and its two neighbouring corners as axes.
    const auto corners = findCorners(graph);
    const int origin = corners.front();
    const auto dOrigin = BFS(graph, origin);
    std::vector<int> axisCorners;
    for (int c : corners) {
        if (dOrigin.at(c) == side - 1) axisCorners.push_back(c);
    }
    assert(axisCorners.size() == 2);
    const auto dX = BFS(graph, axisCorners[0]);
    const auto dY = BFS(graph, axisCorners[1]);

    // Distance to the origin is x + y, distance to the corner at (side - 1, 0) is side - 1 - x + y.
    const auto gridCoordinates = [&](int light) {
        const int x = (dOrigin.at(light) - dX.at(light) + side - 1) / 2;
        const int y = (dOrigin.at(light) - dY.at(light) + side - 1) / 2;
        return pii{x, y};
    };

    // Affine map target = M * grid + t fixed by the three anchors, solved by Cramer's rule.
    const std::array<pii, 3> anchorGrid = {gridCoordinates(1), gridCoordinates(2), gridCoordinates(3)};
    using Num = long double;
    const auto det3 = [](const std::array<std::array<Num, 3>, 3> &m) static {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
               m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
               m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    };
    std::array<std::array<Num, 3>, 3> system{};
    for (int i = 0; i < 3; ++i) system[i] = {(Num)anchorGrid[i].first, (Num)anchorGrid[i].second, 1};
    const Num det = det3(system);
    if (std::abs(det) < 1e-9L) throw std::logic_error("Anchor lights are collinear");

    const auto point = gridCoordinates(query);
    std::array<Num, 2> result{};
    for (int coord = 0; coord < 2; ++coord) {
        // Coefficients (a, b, c) of target_coord = a * x + b * y + c.
        std::array<Num, 3> coefficients{};
        for (int col = 0; col < 3; ++col) {
            auto m = system;
            for (int i = 0; i < 3; ++i) m[i][col] = coord == 0 ? anchorTargets[i].first : anchorTargets[i].second;
            coefficients[col] = det3(m) / det;
        }
        result[coord] = coefficients[0] * point.first + coefficients[1] * point.second + coefficients[2];
    }
    return std::format("{},{}", std::llround(result[0]), std::llround(result[1]));
}

} // namespace solution
