// This software was partially written using Suggestions from GitHub Copilot.
#pragma once

#include <array>
#include <cmath>
#include <compare>
#include <concepts>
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

/// A type usable as a point coordinate: any built-in integer or floating-point type.
template <typename T>
concept PointCoordinate = std::integral<T> || std::floating_point<T>;

template <PointCoordinate T = int, int N = 2>
    requires(N > 1)
class PointTmpl {
   public:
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
    /// Each coordinate is widened before squaring, so the result wraps only if the true squared value exceeds 2^64 - 1.
    [[nodiscard]] std::uint64_t sqr() const
        requires std::integral<T>
    {
        std::uint64_t res = 0;
        for (const T c : coords) {
            const std::uint64_t d = absDiff(c, T{0});
            res += d * d;
        }
        return res;
    }

    /// Returns the squared Euclidean distance to rhs as uint64_t; integral T only.
    /// Differences are taken in 64-bit unsigned arithmetic, so they never overflow T.
    [[nodiscard]] std::uint64_t distSquared(const PointTmpl &rhs) const
        requires std::integral<T>
    {
        std::uint64_t res = 0;
        for (int i = 0; i < N; ++i) {
            const std::uint64_t d = absDiff(coords[i], rhs.coords[i]);
            res += d * d;
        }
        return res;
    }

    /// Returns the Euclidean distance to rhs.
    [[nodiscard]] double dist(const PointTmpl &rhs) const {
        if constexpr (std::integral<T>) {
            return std::sqrt(static_cast<double>(distSquared(rhs)));
        } else {
            double res = 0;
            for (int i = 0; i < N; ++i) {
                const double d = static_cast<double>(coords[i]) - static_cast<double>(rhs.coords[i]);
                res += d * d;
            }
            return std::sqrt(res);
        }
    }

    /// Returns a mutable reference to coordinate i; throws unless 0 <= i < N.
    T &operator[](int i) {
        if (i < 0 || i >= N) {
            throw std::runtime_error(
                "operator is out of range for coordinates, i=" +
                std::to_string(i) + "/" + std::to_string(N));
        }
        return coords[i];
    }

    /// Returns coordinate i; throws unless 0 <= i < N.
    const T &operator[](int i) const {
        if (i < 0 || i >= N) {
            throw std::runtime_error(
                "operator is out of range for coordinates, i=" +
                std::to_string(i) + "/" + std::to_string(N));
        }
        return coords[i];
    }

    /// Lexicographic comparison by coordinates; also provides <, <=, >, >= and !=.
    auto operator<=>(const PointTmpl &rhs) const = default;
    bool operator==(const PointTmpl &rhs) const = default;

    template <PointCoordinate U, int M>
        requires(M > 1)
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

   private:
    /// |a - b| for integral T, computed in uint64_t so it cannot overflow.
    static constexpr std::uint64_t absDiff(T a, T b)
        requires std::integral<T>
    {
        const auto ua = static_cast<std::uint64_t>(a);
        const auto ub = static_cast<std::uint64_t>(b);
        return a >= b ? ua - ub : ub - ua;
    }
};

template <PointCoordinate T, int N>
    requires(N > 1)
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
        res.coords[i] = lhs.coords[i] + rhs.coords[i];
    }
    return res;
}

template<typename T, int N>
PointTmpl<T, N> operator-(const PointTmpl<T, N> &lhs, const PointTmpl<T, N> &rhs) {
    PointTmpl<T, N> res;
    for (int i = 0; i < N; ++i) {
        res.coords[i] = lhs.coords[i] - rhs.coords[i];
    }
    return res;
}

/// Coordinate-wise std::midpoint (integers round towards a).
template<typename T, int N>
PointTmpl<T, N> midpoint(const PointTmpl<T, N> &a, const PointTmpl<T, N> &b) {
    PointTmpl<T, N> res;
    for (int i = 0; i < N; ++i) {
        res.coords[i] = std::midpoint(a.coords[i], b.coords[i]);
    }
    return res;
}

/// Scales every coordinate by x; the result uses the common type, so int * double gives a double point.
template <PointCoordinate T, int N, PointCoordinate M>
PointTmpl<std::common_type_t<T, M>, N> operator*(const PointTmpl<T, N> &lhs, const M x) {
    PointTmpl<std::common_type_t<T, M>, N> res;
    for (int i = 0; i < N; ++i) {
        res.coords[i] = lhs.coords[i] * x;
    }
    return res;
}

}  // namespace aoc_utils

/// Lets PointTmpl be a key of unordered containers.
template <aoc_utils::PointCoordinate T, int N>
    requires(N > 1)
struct std::hash<aoc_utils::PointTmpl<T, N>> {
    std::size_t operator()(const aoc_utils::PointTmpl<T, N> &p) const noexcept {
        std::size_t h = 0;
        for (const auto &c : p.coords) {
            h ^= std::hash<T>{}(c) + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
        }
        return h;
    }
};
