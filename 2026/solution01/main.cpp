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

int main() {
//    auto filepath = get_input_filepath("example_input.txt", 1);
    auto filepath = get_input_filepath("input.txt", 1);
    std::ifstream fin(filepath);
    assert(fin.is_open());
    int num;
    map<int, int> cntsMap;
    while (fin >> num) {
        cntsMap[num]++;
    }
    using pii = pair<int, int>;
    vector<pii> cnts;
    for (auto [num, cnt] : cntsMap) {
        cnts.emplace_back(cnt, num);
    }
    ranges::sort(cnts);
//    cout << cnts[cnts.size() - 1].second * cnts[cnts.size() - 2].second * cnts[cnts.size() - 3].second << endl;
    cout << cnts[0].second * cnts[1].second * cnts[2].second << endl;
    return 0;
}
