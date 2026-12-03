#include <exception>
#include <iostream>

#include "aoc_utils/io_helpers.h"
#include "solution.h"

namespace {

constexpr int kDay = @@DAY@@;

template <class Star>
void run(const char *name, Star star, const solution::Input &input) {
    try {
        std::cout << name << ": " << star(input) << std::endl;
    } catch (const std::exception &e) {
        std::cout << name << ": " << e.what() << std::endl;
    }
}

} // namespace

int main() {
    const auto lines = aoc_utils::read_lines(aoc_utils::get_input_filepath("input.txt", kDay));
    const auto input = solution::parse(lines);
    run("star1", solution::star1, input);
    run("star2", solution::star2, input);
    return 0;
}
