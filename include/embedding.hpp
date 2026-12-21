#pragma once
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace emb {

constexpr std::size_t kDim = 512;
constexpr std::size_t kN = 3;

inline std::uint64_t fnv1a64(const std::string& s) {
    std::uint64_t h = 0xcbf29ce484222325ULL;
    for (unsigned char c : s) { h ^= c; h *= 0x100000001b3ULL; }
    return h;
}

inline std::vector<std::string> tokenize(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    for (unsigned char c : text) {
        if (c == '\'') continue;
        if (std::isalnum(c)) cur += char(std::tolower(c));
        else if (!cur.empty()) { out.push_back(cur); cur.clear(); }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

inline std::vector<float> embed(const std::string& text) {
    std::vector<double> v(kDim, 0.0);

    auto add = [&](const std::string& f) {
        std::uint64_t h = fnv1a64(f);
        v[h % kDim] += (h >> 63) ? -1.0 : 1.0;
    };

    for (const std::string& tok : tokenize(text)) {
        add("w:" + tok);
        std::string s = "<" + tok + ">";
        for (std::size_t i = 0; i + kN <= s.size(); ++i)
            add("g:" + s.substr(i, kN));
    }

    double n = 0;
    for (double x : v) n += x * x;

    n = std::sqrt(n);
    std::vector<float> out(kDim);
    for (std::size_t i = 0; i < kDim; ++i) out[i] = float(n > 0 ? v[i] / n : v[i]);

    return out;
}

}  // namespace emb