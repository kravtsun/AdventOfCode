#pragma once
// Helpers for char grids stored as std::vector<std::string>, addressed (row, col).

#include <array>
#include <concepts>
#include <cstddef>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace aoc_utils::grid {

/// The four orthogonal directions, in this order; reverse_dir(k) == k ^ 1.
enum class Dir { UP = 0, DOWN, LEFT, RIGHT };
inline constexpr int NDIR = 4;
/// Row and column step for each Dir.
inline constexpr std::array<int, NDIR> DI{-1, +1, 0, 0};
inline constexpr std::array<int, NDIR> DJ{0, 0, -1, +1};

/// Returns the direction opposite to k (UP <-> DOWN, LEFT <-> RIGHT).
[[nodiscard]] constexpr int reverse_dir(int k) {
    return k ^ 1;
}

/// Returns true if (i, j) lies inside the grid; the width is taken from row 0.
template <std::integral I>
[[nodiscard]] bool in_bounds(const std::vector<std::string> &g, I i, I j) {
    return std::cmp_greater_equal(i, 0) && std::cmp_less(i, g.size()) && std::cmp_greater_equal(j, 0) &&
           std::cmp_less(j, g[0].size());
}

/// Returns true if (i, j) lies inside the grid and is not a wall.
template <std::integral I>
[[nodiscard]] bool is_free(const std::vector<std::string> &g, I i, I j, char wall = '#') {
    return in_bounds(g, i, j) && g[i][j] != wall;
}

/// Row-major range of (i, j) over an n x m grid, for structured bindings.
template <std::integral I>
[[nodiscard]] auto cells(I n, I m) {
    return std::views::cartesian_product(std::views::iota(I{0}, n), std::views::iota(I{0}, m));
}

}  // namespace aoc_utils::grid
