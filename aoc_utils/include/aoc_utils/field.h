#pragma once

#include <iosfwd>
#include <stdexcept>
#include <string>
#include <vector>

#include "aoc_utils/point.h"

namespace aoc_utils {

class Field {
   public:
    using Point = aoc_utils::PointTmpl<int, 2>;
    /// Constructs the field from grid rows; throws if the rows differ in length.
    explicit Field(std::vector<std::string> lines);

    /// Returns true if p lies inside the grid bounds.
    [[nodiscard]] bool is_good_point(const Point &p) const;

    /// Returns a mutable reference to the cell at p; throws if p is out of bounds.
    char &operator[](const Point &p);

    /// Returns the cell at p without bounds checking.
    const char &operator[](const Point &p) const;

    /// Returns the number of rows.
    [[nodiscard]] int height() const;

    /// Returns the number of columns (length of the first row).
    [[nodiscard]] int width() const;

    /// Returns the underlying grid rows.
    [[nodiscard]] const std::vector<std::string> &get_lines() const;

    /// Returns the first cell (row-major) holding symbol; throws if there is none.
    [[nodiscard]] Point symbol_location(char symbol) const;

   private:
    std::vector<std::string> lines;
    /// Throws if the grid is empty or if any row width differs from the first.
    void checkLines() const;
};

std::ostream &operator<<(std::ostream & os, const Field &f);

} // namespace aoc_utils