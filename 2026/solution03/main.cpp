// This software was partially written using Suggestions from GitHub Copilot.
#include <iostream>
#include <string>
#include <algorithm>
#include <bits/stdc++.h>
#include "aoc_utils/io_helpers.h"

using namespace std;

using aoc_utils::read_lines;
using aoc_utils::char2digit;
using aoc_utils::get_input_filepath;

int star1(const vector<string> &lines) {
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

int main() {
    // 627 - too low
//    auto filepath = get_input_filepath("example_input.txt", 3);
    auto filepath = get_input_filepath("input.txt", 3);
    auto lines = aoc_utils::read_lines(filepath);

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

    cout << res << endl;



    return 0;
}
