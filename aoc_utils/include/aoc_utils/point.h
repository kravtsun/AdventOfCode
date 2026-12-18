// This software was partially written using Suggestions from GitHub Copilot.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace aoc_utils {
template <typename T = int, int N = 2>
class PointTmpl {
   public:
    static_assert(N > 1, "Number of coordinates should be bigger than 1");
    std::array<T, N> coords;

    /// Constructs a point from an array of coordinates.
    explicit PointTmpl(const std::array<T, N> &arr) : coords(arr) {}

    /// Constructs a 2D point from x and y.
    PointTmpl(T x, T y)
        requires(N == 2)
        : coords({x, y}) {}

    /// Constructs a 3D point from x, y and z.
    PointTmpl(T x, T y, T z)
        requires(N == 3)
        : coords({x, y, z}) {}

    /// Constructs a point with all coordinates set to zero.
    PointTmpl() : coords({0}) {}

    /// Default copy constructor.
    PointTmpl(const PointTmpl &rhs) = default;

    /// Default move constructor.
    PointTmpl(PointTmpl &&rhs) = default;

    /// Default copy assignment.
    PointTmpl &operator=(const PointTmpl &rhs) = default;

    /// Default move assignment.
    PointTmpl &operator=(PointTmpl &&rhs) = default;

    /// Returns the first coordinate (read-only).
    [[nodiscard]] const T &first() const {
        return coords[0];
    }

    /// Returns a mutable reference to the first coordinate.
    T &first() {
        return coords[0];
    }

    /// Returns the second coordinate (read-only).
    [[nodiscard]] const T &second() const {
        return coords[1];
    }

    /// Returns a mutable reference to the second coordinate.
    T &second() {
        return coords[1];
    }

    /// Returns the x (first) coordinate (read-only).
    [[nodiscard]] const T &x() const {
        return coords[0];
    }

    /// Returns a mutable reference to the x (first) coordinate.
    T &x() {
        return coords[0];
    }

    /// Returns the y (second) coordinate (read-only).
    [[nodiscard]] const T &y() const {
        return coords[1];
    }

    /// Returns a mutable reference to the y (second) coordinate.
    T &y() {
        return coords[1];
    }

    /// Returns the z (third) coordinate (read-only).
    [[nodiscard]] const T &z() const
        requires(N >= 3)
    {
        return coords[2];
    }

    /// Returns a mutable reference to the z (third) coordinate.
    T &z()
        requires(N >= 3)
    {
        return coords[2];
    }

    /// Returns the squared length (sum of squared coordinates) as uint64_t; integral T only.
    [[nodiscard]] auto sqr() const {
        static_assert(std::is_integral_v<T>);
        std::uint64_t res = 0;
        for (int i = 0; i < N; ++i) {
            res += coords[i] * coords[i];
        }
        return res;
    }

    /// Returns the squared Euclidean distance to rhs as uint64_t; integral T only.
    [[nodiscard]] auto distSquared(const PointTmpl &rhs) const {
        static_assert(std::is_integral_v<T>);
        std::uint64_t res = 0;
        for (int i = 0; i < N; ++i) {
            auto coords_diff =
                static_cast<std::make_signed_t<T>>(coords[i]) - rhs.coords[i];
            res += coords_diff * coords_diff;
        }
        return res;
    }

    /// Returns the Euclidean distance to rhs.
    [[nodiscard]] double dist(const PointTmpl &rhs) const {
        return std::sqrt(static_cast<double>(distSquared(rhs)));
    }

    /// Returns a mutable reference to coordinate i; throws if i >= N.
    T &operator[](int i) {
        if (i >= N) {
            throw std::runtime_error(
                "operator is out of range for coordinates, i=" +
                std::to_string(i) + "/" + std::to_string(N));
        }
        return coords[i];
    }

    /// Returns coordinate i; throws if i >= N.
    const T &operator[](int i) const {
        if (i >= N) {
            throw std::runtime_error(
                "operator is out of range for coordinates, i=" +
                std::to_string(i) + "/" + std::to_string(N));
        }
        return coords[i];
    }

    template <typename U, int M>
    friend std::ostream &operator<<(std::ostream &os, const PointTmpl<U, M> &p);

    /// Formats the point as comma-separated coordinates, e.g. "1, 2".
    std::string to_string() const {
        std::ostringstream os;
        os << *this;
        return os.str();
    }

    /// Returns the 2D neighbour with x decreased by one.
    [[nodiscard]] auto left() const
        requires(N == 2)
    {
        std::array<T, N> newCoords = coords;
        newCoords[0]--;
        return PointTmpl<T, N>(newCoords);
    }

    /// Returns the 2D neighbour with x increased by one.
    [[nodiscard]] auto right() const
        requires(N == 2)
    {
        std::array<T, N> newCoords = coords;
        newCoords[0]++;
        return PointTmpl<T, N>(newCoords);
    }

    /// Returns the 2D neighbour with y decreased by one (one row up).
    [[nodiscard]] auto up() const
        requires(N == 2)
    {
        std::array<T, N> newCoords = coords;
        newCoords[1]--;
        return PointTmpl<T, N>(newCoords);
    }

    /// Returns the 2D neighbour with y increased by one (one row down).
    [[nodiscard]] auto down() const
        requires(N == 2)
    {
        std::array<T, N> newCoords = coords;
        newCoords[1]++;
        return PointTmpl<T, N>(newCoords);
    }
};

template <typename T, int N>
std::ostream &operator<<(std::ostream &os, const PointTmpl<T, N> &p) {
    for (int i = 0; i < N; ++i) {
        if (i) {
            os << ", ";
        }
        os << p[i];
    }
    return os;
}


template<typename T, int N>
PointTmpl<T, N> operator+(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    PointTmpl<T, N> res;
    for (int i = 0; i < N; ++i) {
        res[i] = lhs[i] + rhs[i];
    }
    return res;
}

template<typename T, int N>
PointTmpl<T, N> operator-(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    PointTmpl<T, N> res;
    for (int i = 0; i < N; ++i) {
        res[i] = lhs[i] - rhs[i];
    }
    return res;
}

/// Coordinate-wise std::midpoint (integers round towards a).
template<typename T, int N>
PointTmpl<T, N> midpoint(const PointTmpl<T, N> &a, const PointTmpl<T, N> &b) {
    PointTmpl<T, N> res;
    for (int i = 0; i < N; ++i) {
        res[i] = std::midpoint(a[i], b[i]);
    }
    return res;
}

template<typename T, int N, typename MultiplierType>
PointTmpl<MultiplierType, N> operator*(const PointTmpl<T, N> &lhs, const MultiplierType x) {
    PointTmpl<MultiplierType, N> res;
    for (int i = 0; i < N; ++i) {
        res[i] = lhs[i] * x;
    }
    return res;
}

template<typename T, int N>
bool operator<(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    for (int i = 0; i < N; ++i) {
        if (lhs[i] != rhs[i]) return lhs[i] < rhs[i];
    }
    return false;
}

template<typename T, int N>
bool operator==(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    for (int i = 0; i < N; ++i) {
        if (lhs[i] != rhs[i]) return false;
    }
    return true;
}


template<typename T, int N>
bool operator!=(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    return !(lhs == rhs);
}

}  // namespace aoc_utils

/// Lets PointTmpl be a key of unordered containers.
template <typename T, int N>
struct std::hash<aoc_utils::PointTmpl<T, N>> {
    std::size_t operator()(const aoc_utils::PointTmpl<T, N> &p) const noexcept {
        std::size_t h = 0;
        for (const auto &c : p.coords) {
            h ^= std::hash<T>{}(c) + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
        }
        return h;
    }
};
