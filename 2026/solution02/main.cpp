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

void star1() {
    //    auto filepath = get_input_filepath("example_input.txt", 2); // 16, 11, 30, 35
    auto filepath = get_input_filepath("input.txt", 2);
    std::ifstream fin(filepath);
    std::string line;

    std::string chars = "roygbv";
    while (std::getline(fin, line)) {
        int res = 0;
        if (!line.empty() && isspace(line.back())) {
            line.pop_back();
        }
        int pos = 0;
        for (auto c : line) {
            auto charPos = (int)chars.find(c);
            assert(charPos != std::string::npos);
            if (charPos <= pos) {
                res += charPos + chars.size() - pos;
            } else {
                res += charPos - pos;
            }
            pos = charPos;
        }
        std::cout << res << endl;
    }
}

int main() {
//    auto filepath = get_input_filepath("example_input2.txt", 2); // 32, 33, 55, 103
    auto filepath = get_input_filepath("input.txt", 2);
    std::ifstream fin(filepath);
    std::string line;

    std::string chars = "roygbv";
    string newChars = "rvbgyo";
//    auto reverseChars = chars;
//    std::reverse(reverseChars.begin(), reverseChars.end());

    while (std::getline(fin, line)) {
        if (!line.empty() && isspace(line.back())) {
            line.pop_back();
        }
        map<char, int> charCnt;
        for (auto c : line) charCnt[c]++;
        int res = 0;
        int prevCharPos = 0;
        for (auto c : newChars) {
            if (charCnt[c] == 0) continue;
            auto nextCharPos = (int)chars.find(c);
            assert(nextCharPos != string::npos);
            if (nextCharPos != prevCharPos) {
                if (nextCharPos > prevCharPos) {
                    res += nextCharPos - prevCharPos;
                } else {
                    res += chars.size() + nextCharPos - prevCharPos;
                }
                charCnt[c]--;
            }
            prevCharPos = nextCharPos;

            res += chars.size() * charCnt[c];
        }

        std::cout << res << endl;
    }
    return 0;
}
