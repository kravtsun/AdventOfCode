#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace solution {

using Input = std::vector<std::string>;
using Answer = std::int64_t;

inline Input parse(const std::vector<std::string> &lines) {
    return lines;
}

inline Answer star1([[maybe_unused]] const Input &input) {
    throw std::logic_error("star1 is not implemented");
}

inline Answer star2([[maybe_unused]] const Input &input) {
    throw std::logic_error("star2 is not implemented");
}

} // namespace solution
