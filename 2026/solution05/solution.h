#pragma once

#include <algorithm>
#include <cassert>
#include <cctype>
#include <climits>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace solution {

inline bool allDigits(const std::string &s) {
    return std::ranges::all_of(s, [](unsigned char c) { return std::isdigit(c); });
}

struct Processor {
    /// Virtual destructor so processors can be destroyed through a base pointer.
    virtual ~Processor() = default;
    /// Applies this button's operation to num and returns the result.
    virtual int64_t process(int64_t num) = 0;
};

struct Appender : Processor {
    /// Parses an all-digit token as the number to append; throws otherwise.
    Appender(std::string s) {
        if (!allDigits(s)) {
            throw std::invalid_argument("Appender can only append digits");
        }
        appendNum = std::stoll(s);
    }

    /// Appends appendNum's digits to num (yields appendNum itself when num is 0).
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
    /// Parses a "*N" token into the factor; throws if it does not start with '*'.
    Multiplier(std::string s) {
        if (!s.starts_with('*')) {
            throw std::invalid_argument("Multiplier must start with '*'");
        }
        factor = std::stoll(s.substr(1));
    }

    /// Returns num multiplied by factor.
    int64_t process(int64_t num) override {
        return num * factor;
    }

    int64_t factor;
};

struct Divider : Processor {
    /// Parses a "/N" token into the divisor; throws if it does not start with '/'.
    Divider(std::string s) {
        if (!s.starts_with('/')) {
            throw std::invalid_argument("Divider must start with '/'");
        }
        divisor = std::stoll(s.substr(1));
    }

    /// Returns num divided by divisor (integer division).
    int64_t process(int64_t num) override {
        return num / divisor;
    }

    int64_t divisor;
};

struct Replacer : Processor {
    /// Splits an "A->B" token into the from/to digit strings; throws if "->" is missing.
    Replacer(std::string s) {
        std::string l, r;
        bool splitterFound = false;
        const int n = std::ssize(s);
        for (int i = 0; i < n; ++i) {
            if (i > 0 && s[i] == '-' && i + 1 < n && s[i + 1] == '>') {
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

    /// Replaces every occurrence of from with to in num's digits and parses the result.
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
    /// Accepts only the "oct" token; throws otherwise.
    OctalConverter(std::string s) {
        if (s != "oct") {
            throw std::invalid_argument("OctalConverter must be 'oct'");
        }
    }
    /// Returns num's octal digits read back as a decimal number.
    int64_t process(int64_t num) override {
        std::stringstream ss;
        ss << std::oct << num;
        return std::stoll(ss.str());
    }
};

struct Backspacer : Processor {
    /// Accepts only the "bksp" token; throws otherwise.
    Backspacer(std::string s) {
        if (s != "bksp") {
            throw std::invalid_argument("Backspacer must be 'backspace'");
        }
    }

    /// Drops num's last decimal digit (returns 0 for a single-digit num).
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
    /// Creates the processor for token s (*N, /N, A->B, oct, bksp or digits); throws on bad input.
    static std::unique_ptr<Processor> parse(std::string s) {
        if (s.empty()) {
            throw std::invalid_argument("Processor string cannot be empty");
        }

        if (s.front() == '[' || s.back() == ']') {
            throw std::invalid_argument("Processor string must not be enclosed in []");
        }

        if (s.starts_with('*')) {
            return std::make_unique<Multiplier>(s);
        } else if (s.starts_with('/')) {
            return std::make_unique<Divider>(s);
        } else if (s.contains("->")) {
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
    const int n = std::ssize(s);
    for (int i = 0; i < n; ++i) {
        while (i < n && std::isspace(static_cast<unsigned char>(s[i]))) i++;
        if (i == n) break;
        if (s[i] != '[') {
            throw std::invalid_argument("Expected '[' at position " + std::to_string(i));
        }
        i++;
        int j = i;
        for (; j < n && s[j] != ']'; ++j);
        if (j == n) {
            throw std::invalid_argument("Unterminated '[' before position " + std::to_string(i));
        }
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
                if (nextNum > maxResults || results.contains(nextNum)) {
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
