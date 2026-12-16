#pragma once

#include <bits/stdc++.h>

namespace solution {

inline bool allDigits(const std::string &s) {
    return std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c); });
}

struct Processor {
    virtual int64_t process(int64_t num) = 0;
};

struct Appender : Processor {
    Appender(std::string s) {
        if (!allDigits(s)) {
            throw std::invalid_argument("Appender can only append digits");
        }
        appendNum = std::stoll(s);
    }

    int64_t process(int64_t num) override {
        if (num == 0) {
            return appendNum;
        } else {
            auto resString = std::to_string(num) + std::to_string(appendNum);
            auto res = std::stoll(resString);
            return res;
        }
    }

    int64_t appendNum;
};

struct Multiplier : Processor {
    Multiplier(std::string s) : factor(factor) {
        if (s.front() != '*') {
            throw std::invalid_argument("Multiplier must start with '*'");
        }
        factor = std::stoll(s.substr(1));
    }

    int64_t process(int64_t num) override {
        return num * factor;
    }

    int64_t factor;
};

struct Divider : Processor {
    Divider(std::string s) : divisor(divisor) {
        if (s.front() != '/') {
            throw std::invalid_argument("Divider must start with '/'");
        }
        divisor = std::stoll(s.substr(1));
    }

    int64_t process(int64_t num) override {
        return num / divisor;
    }

    int64_t divisor;
};

struct Replacer : Processor {
    Replacer(std::string s) {
        std::string l, r;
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
            throw std::invalid_argument("Replacer must contain '->' to separate from and to strings");
        }
        from = l, to = r;
    }

    int64_t process(int64_t num) override {
        std::string numStr = std::to_string(num);
        std::size_t pos = 0;
        while ((pos = numStr.find(from, pos)) != std::string::npos) {
            numStr.replace(pos, from.length(), to);
            pos += to.length();
        }
        return std::stoll(numStr);
    }

    std::string from, to;
};

struct OctalConverter : Processor {
    OctalConverter(std::string s) {
        if (s != "oct") {
            throw std::invalid_argument("OctalConverter must be 'oct'");
        }
    }
    int64_t process(int64_t num) override {
        std::stringstream ss;
        ss << std::oct << num;
        return std::stoll(ss.str());
    }
};

struct Backspacer : Processor {
    Backspacer(std::string s) {
        if (s != "bksp") {
            throw std::invalid_argument("Backspacer must be 'backspace'");
        }
    }

    int64_t process(int64_t num) override {
        std::string numStr = std::to_string(num);
        if (numStr.length() > 1) {
            numStr.pop_back();
            return std::stoll(numStr);
        } else {
            return 0;
        }
    }
};

struct ProcessorFactory {
    static std::unique_ptr<Processor> parse(std::string s) {
        if (s.front() == '[' || s.back() == ']') {
            throw std::invalid_argument("Processor string must not be enclosed in []");
        }

        if (s.empty()) {
            throw std::invalid_argument("Processor string cannot be empty");
        }

        if (s.front() == '*') {
            return std::make_unique<Multiplier>(s);
        } else if (s.front() == '/') {
            return std::make_unique<Divider>(s);
        } else if (s.find("->") != std::string::npos) {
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

using Task = std::vector<std::unique_ptr<Processor>>;
using Answer = std::int64_t;

inline Task parse(const std::vector<std::string> &lines) {
    assert(lines.size() == 1);
    std::vector<std::unique_ptr<Processor>> res;
    auto s = lines[0];
    for (int i = 0; i < s.size(); ++i) {
        if (std::isspace(s[i])) i++;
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
    std::set<int64_t> results;
    std::queue<std::pair<int64_t, int>> q; // current number, current operation index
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
