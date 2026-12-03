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

inline Answer star1([[maybe_unused]] const Input &lines) {
    int res = 0;
    for (int i = 0; i < lines.size(); ++i) {
        for (int j = 0; j < lines[0].size(); ++j) {
            if (lines[i][j] == '.') continue;
            for (int ii = i + 1; ii < lines.size() && j + (ii - i) < lines[0].size(); ++ii) {
                int jj = j + (ii - i);
//                for (int jj = j + 1; jj < lines[0].size(); ++jj) {
                if (lines[ii][jj] == '.') continue;
                if (lines[i][j] == lines[ii][jj] && lines[i][jj] != '.' && lines[ii][j] != '.') {
//                        std::cout << i << " " << j << " " << ii << " " << jj << std::endl;
                    res++;
                }
//                }
            }
        }
    }
    return res;
}

inline Answer star2([[maybe_unused]] const Input &lines) {
    int res = 0;
    for (int i = 0; i < lines.size(); ++i) {
        for (int j = 0; j < lines[0].size(); ++j) {
            if (lines[i][j] == '.') continue;
            for (int ii = i; ii < lines.size(); ++ii) {
                for (int jj = j + 1; jj < lines[0].size(); ++jj) {
                    if (lines[ii][jj] == '.') continue;

//                1, 3;
//                3, -1;
//                -1, -3;
//                -3, 1;

                    int di = ii - i;
                    int dj = jj - j;

                    int i3 = ii + dj;
                    int j3 = jj - di;

                    int i4 = i3 - di;
                    int j4 = j3 - dj;

                    if (i3 < 0 || i3 >= lines.size() || j3 < 0 || j3 >= lines[0].size()) continue;
                    if (i4 < 0 || i4 >= lines.size() || j4 < 0 || j4 >= lines[0].size()) continue;
                    if (lines[i3][j3] != '.' && lines[i4][j4] != '.') {
                        res++;
                    }
                }
            }
        }
    }
    return res;
}

} // namespace solution
