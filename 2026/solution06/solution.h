#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <format>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace solution {

// Adjacency lists indexed by light id; ids that never occur in the input have an empty list.
using Graph = std::vector<std::vector<int>>;
using Answer = std::int64_t;
using pii = std::pair<int, int>;

inline Graph parse(const std::vector<std::string> &lines) {
    Graph graph;
    const auto addEdge = [&](int a, int b) {
        graph.resize(std::max<std::size_t>(graph.size(), std::max(a, b) + 1));
        graph[a].push_back(b);
        graph[b].push_back(a);
    };
    for (const auto &line : lines) {
        const char *p = line.data();
        const char *const end = p + line.size();
        int first = -1;
        while (p != end) {
            if (*p == '-' || *p == ',' || *p == ' ' || *p == '\t' || *p == '\r') {
                ++p;
                continue;
            }
            int value;
            const auto [next, ec] = std::from_chars(p, end, value);
            if (ec != std::errc{} || value < 0) {
                throw std::invalid_argument("Unexpected character in line: " + line);
            }
            p = next;
            if (first < 0) {
                first = value;
            } else {
                addEdge(first, value);
            }
        }
    }
    return graph;
}

[[nodiscard]] inline std::vector<int> BFS(const Graph &graph, int start) {
    std::vector<int> distance(graph.size(), -1);
    std::queue<int> q;
    q.push(start);
    distance[start] = 0;
    while (!q.empty()) {
        const int v = q.front();
        q.pop();

        for (const int to : graph[v]) {
            if (distance[to] != -1) continue;
            distance[to] = distance[v] + 1;
            q.push(to);
        }
    }
    return distance;
}

[[nodiscard]] inline std::vector<int> findCorners(const Graph &graph) {
    std::vector<int> corners;
    for (int i = 0; i < std::ssize(graph); ++i) {
        if (graph[i].size() == 2) {
            corners.push_back(i);
        }
    }
    return corners;
}

[[nodiscard]] inline int star1(const Graph &graph) {
    const auto corners = findCorners(graph);
    std::vector<std::vector<int>> cornerToDistances;
    for (const int corner : corners) {
        cornerToDistances.push_back(BFS(graph, corner));
    }

    if (!corners.empty()) {
        for (int i = 0; i < std::ssize(graph); ++i) {
            if (graph[i].empty()) continue;
            const int d = cornerToDistances.front()[i];
            if (d < 0) continue; // not connected to the corners
            if (std::ranges::all_of(cornerToDistances, [&](const auto &distances) { return distances[i] == d; })) {
                return i;
            }
        }
    }
    throw std::runtime_error("No center found");
}

// Lights 1, 2 and 3 are the anchors whose real-world positions the puzzle statement gives.
inline constexpr std::array<int, 3> kAnchorLights = {1, 2, 3};

// Values quoted in the puzzle statement (not present in the input file): the positions of the
// anchor lights and the light whose position is asked for.
struct PuzzleConstants {
    std::array<pii, 3> anchors;
    int query;
};

inline constexpr PuzzleConstants kSampleConstants{{pii{11, 20}, pii{10, 22}, pii{12, 20}}, 7};
inline constexpr PuzzleConstants kRealConstants{{pii{47, 30}, pii{29, 59}, pii{56, 35}}, 2026};

// The statement uses different anchors/query for its sample than for the real puzzle, and the input
// carries no marker for it. The real puzzle asks about light 2026, so the sample is the input without it.
[[nodiscard]] inline const PuzzleConstants &selectConstants(const Graph &graph) {
    const bool isReal = kRealConstants.query < std::ssize(graph) && !graph[kRealConstants.query].empty();
    return isReal ? kRealConstants : kSampleConstants;
}

[[nodiscard]] inline std::string star2(const Graph &graph) {
    const auto &[anchorTargets, query] = selectConstants(graph);

    const int lightCount = static_cast<int>(
        std::ranges::count_if(graph, [](const auto &neighbors) { return !neighbors.empty(); }));
    int side = 0;
    while (side * side < lightCount) ++side;
    if (side * side != lightCount) throw std::runtime_error("Lights do not form a square grid");

    // Corners are the only lights with two wires; take one as the origin and its two neighbouring corners as axes.
    const auto corners = findCorners(graph);
    if (corners.empty()) throw std::runtime_error("No corners found");
    const int origin = corners.front();
    const auto dOrigin = BFS(graph, origin);
    std::vector<int> axisCorners;
    for (const int c : corners) {
        if (dOrigin[c] == side - 1) axisCorners.push_back(c);
    }
    if (axisCorners.size() != 2) throw std::runtime_error("Expected exactly two corners adjacent to the origin");
    const auto dX = BFS(graph, axisCorners[0]);
    const auto dY = BFS(graph, axisCorners[1]);

    // Distance to the origin is x + y, distance to the corner at (side - 1, 0) is side - 1 - x + y.
    const auto gridCoordinates = [&](int light) {
        if (light < 0 || light >= std::ssize(graph) || dOrigin[light] < 0 || dX[light] < 0 || dY[light] < 0) {
            throw std::invalid_argument("Light " + std::to_string(light) + " is not connected to the grid");
        }
        const int x = (dOrigin[light] - dX[light] + side - 1) / 2;
        const int y = (dOrigin[light] - dY[light] + side - 1) / 2;
        return pii{x, y};
    };

    // Affine map target = M * grid + t fixed by the three anchors, solved by Cramer's rule in exact integers.
    using Num = std::int64_t;
    using Matrix = std::array<std::array<Num, 3>, 3>;
    const auto det3 = [](const Matrix &m) static {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
               m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
               m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    };
    Matrix system{};
    for (int i = 0; i < 3; ++i) {
        const auto [x, y] = gridCoordinates(kAnchorLights[i]);
        system[i] = {x, y, 1};
    }
    const Num det = det3(system);
    if (det == 0) throw std::logic_error("Anchor lights are collinear");

    const auto [px, py] = gridCoordinates(query);
    std::array<Num, 2> result{};
    for (int coord = 0; coord < 2; ++coord) {
        // Numerators of the coefficients (a, b, c) of target_coord = (a * x + b * y + c) / det.
        std::array<Num, 3> numerators{};
        for (int col = 0; col < 3; ++col) {
            auto m = system;
            for (int i = 0; i < 3; ++i) m[i][col] = coord == 0 ? anchorTargets[i].first : anchorTargets[i].second;
            numerators[col] = det3(m);
        }
        const Num numerator = numerators[0] * px + numerators[1] * py + numerators[2];
        if (numerator % det != 0) throw std::runtime_error("Anchor map does not yield integer coordinates");
        result[coord] = numerator / det;
    }
    return std::format("{},{}", result[0], result[1]);
}

} // namespace solution
