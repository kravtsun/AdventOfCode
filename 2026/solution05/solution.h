#pragma once

#include <bits/stdc++.h>

using namespace std;

namespace solution {

inline bool allDigits(const std::string &s) {
    return std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c); });
}

struct Processor {
    virtual int64_t process(int64_t num) = 0;
};

struct Appender : Processor {
    Appender(string s) {
        if (!allDigits(s)) {
            throw invalid_argument("Appender can only append digits");
        }
        appendNum = stoll(s);
    }

    int64_t process(int64_t num) override {
        if (num == 0) {
            return appendNum;
        } else {
            auto resString = to_string(num) + to_string(appendNum);
            auto res = stoll(resString);
            return res;
        }
    }

    int64_t appendNum;
};

struct Multiplier : Processor {
    Multiplier(string s) : factor(factor) {
        if (s.front() != '*') {
            throw invalid_argument("Multiplier must start with '*'");
        }
        factor = stoll(s.substr(1));
    }

    int64_t process(int64_t num) override {
        return num * factor;
    }

    int64_t factor;
};

struct Divider : Processor {
    Divider(string s) : divisor(divisor) {
        if (s.front() != '/') {
            throw invalid_argument("Divider must start with '/'");
        }
        divisor = stoll(s.substr(1));
    }

    int64_t process(int64_t num) override {
        return num / divisor;
    }

    int64_t divisor;
};

struct Replacer : Processor {
    Replacer(string s) {
        string l, r;
        bool splitterFound = false;
        for (int i = 0; i < s.size(); ++i) {
            if (i > 0 && s[i] == '-' && i + 1 < s.size() && s[i + 1] == '>') {
                splitterFound = true;
                i = i + 1; // skip '>'
            } else {
                if (!splitterFound) {
                    l += s[i];
                } else {
                    r += s[i];
                }
            }
        }
        if (!splitterFound) {
            throw invalid_argument("Replacer must contain '->' to separate from and to strings");
        }
        from = l, to = r;
    }

    int64_t process(int64_t num) override {
        string numStr = to_string(num);
        size_t pos = 0;
        while ((pos = numStr.find(from, pos)) != string::npos) {
            numStr.replace(pos, from.length(), to);
            pos += to.length();
        }
        return stoll(numStr);
    }

    string from, to;
};

struct OctalConverter : Processor {
    OctalConverter(string s) {
        if (s != "oct") {
            throw invalid_argument("OctalConverter must be 'oct'");
        }
    }
    int64_t process(int64_t num) override {
        stringstream ss;
        ss << oct << num;
        return stoll(ss.str());
    }
};

struct Backspacer : Processor {
    Backspacer(string s) {
        if (s != "bksp") {
            throw invalid_argument("Backspacer must be 'backspace'");
        }
    }

    int64_t process(int64_t num) override {
        string numStr = to_string(num);
        if (numStr.length() > 1) {
            numStr.pop_back();
            return stoll(numStr);
        } else {
            return 0;
        }
    }
};

struct ProcessorFactory {
    static unique_ptr<Processor> parse(string s) {
        if (s.front() == '[' || s.back() == ']') {
            throw invalid_argument("Processor string must not be enclosed in []");
        }

        if (s.empty()) {
            throw invalid_argument("Processor string cannot be empty");
        }

        if (s.front() == '*') {
            return std::make_unique<Multiplier>(s);
        } else if (s.front() == '/') {
            return std::make_unique<Divider>(s);
        } else if (s.find("->") != string::npos) {
            return std::make_unique<Replacer>(s);
        } else if (s == "oct") {
            return std::make_unique<OctalConverter>(s);
        } else if (s == "bksp") {
            return std::make_unique<Backspacer>(s);
        } else {
            if (!allDigits(s)) {
                throw std::invalid_argument("Appender can only append digits");
            }
            return std::make_unique<Appender>(s);
        }
    }
};

using Task = std::vector<unique_ptr<Processor>>;
using Answer = std::int64_t;

inline Task parse(const std::vector<std::string> &lines) {
    assert(lines.size() == 1);
    std::vector<unique_ptr<Processor>> res;
    auto s = lines[0];
    for (int i = 0; i < s.size(); ++i) {
        if (isspace(s[i])) i++;
        assert(s[i] == '[');
        i++;
        int j = i;
        for (; j < s.size() && s[j] != ']'; ++j);
        assert(s[j] == ']');
        auto processorStr = s.substr(i, j - i);
        res.push_back(ProcessorFactory::parse(processorStr));
        i = j;
    }
    return res;
}

inline Answer solve(const Task &processors, const int maxOperations, const int64_t maxResults = LLONG_MAX) {
    set<int64_t> results;
    queue<pair<int64_t, int>> q; // current number, current operation index
    q.emplace(0, 0);
    results.insert(0);

    while (!q.empty()) {
        auto [num, op] = q.front();
        q.pop();

        if (op + 1 <= maxOperations) {
            for (const auto &p : processors) {
                auto nextNum = p->process(num);
                if (nextNum > maxResults || results.count(nextNum) > 0) {
                    continue; // already processed this state
                }
                results.insert(nextNum);
                q.emplace(nextNum, op + 1);
            }
        }
    }
    return std::ranges::fold_left(results, 0LL, std::plus<>{});
}

inline Answer star1(const Task &processors) {
    return solve(processors, 3);
}

inline Answer star2(const Task &processors) {
    return solve(processors, INT_MAX, 10000 - 1);
}

} // namespace solution
