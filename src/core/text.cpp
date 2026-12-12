#include "text.hpp"
#include <cstdint>

namespace fin {

std::string formatMoney(Money cents, bool sign) {
    char buf[48];
    char* p = buf + sizeof buf;
    const bool neg = cents < 0;
    std::uint64_t v = neg ? std::uint64_t(-(cents + 1)) + 1 : std::uint64_t(cents);
    const unsigned c = unsigned(v % 100);
    v /= 100;
    *--p = char('0' + c % 10);
    *--p = char('0' + c / 10);
    *--p = '.';
    int g = 0;
    do {
        if (g && g % 3 == 0) *--p = ',';
        *--p = char('0' + v % 10);
        v /= 10;
        ++g;
    } while (v);
    std::string out = neg ? "−S/ " : sign ? "+S/ " : "S/ ";
    out.append(p, size_t(buf + sizeof buf - p));
    return out;
}

Money parseMoney(std::string_view in) {
    std::string t;
    t.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i) {
        const char ch = in[i];
        if (ch == ' ') continue;
        if (ch == 'S' && i + 1 < in.size() && in[i + 1] == '/') { ++i; continue; }
        t += ch;
    }
    if (t.empty()) return -1;
    const auto lc = t.rfind(','), ld = t.rfind('.');
    if (lc != std::string::npos && ld != std::string::npos) {
        const char drop = lc < ld ? ',' : '.';                // 1,234.50 o 1.234,50
        std::erase(t, drop);
        for (auto& ch : t) if (ch == ',') ch = '.';
    } else if (lc != std::string::npos) {
        if (t.size() - lc - 1 <= 2) t[lc] = '.';              // 12,5 → decimal
        else std::erase(t, ',');                              // 1,234 → miles
    }
    Money whole = 0, frac = 0;
    int fd = 0;
    bool dot = false, any = false;
    for (char ch : t) {
        if (ch == '.') { if (dot) return -1; dot = true; continue; }
        if (ch < '0' || ch > '9') return -1;
        any = true;
        if (!dot) { whole = whole * 10 + (ch - '0'); if (whole > 9'000'000'000'000LL) return -1; }
        else if (fd < 2) { frac = frac * 10 + (ch - '0'); ++fd; }
    }
    if (!any) return -1;
    if (fd == 1) frac *= 10;
    return whole * 100 + frac;
}

std::string fold(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { out += char(c >= 'A' && c <= 'Z' ? c + 32 : c); continue; }
        if (c == 0xC3 && i + 1 < s.size()) {                  // Latin-1 en UTF-8
            const auto d = static_cast<unsigned char>(s[++i]) | 0x20;  // a minúscula
            switch (d) {
                case 0xA1: case 0xA0: case 0xA4: out += 'a'; break;
                case 0xA9: case 0xA8: case 0xAB: out += 'e'; break;
                case 0xAD: case 0xAC: case 0xAF: out += 'i'; break;
                case 0xB3: case 0xB2: case 0xB6: out += 'o'; break;
                case 0xBA: case 0xB9: case 0xBC: out += 'u'; break;
                case 0xB1: out += 'n'; break;
                default: out += s[i - 1]; out += s[i];
            }
            continue;
        }
        out += char(c);
    }
    return out;
}

std::vector<std::string_view> words(std::string_view s) {
    std::vector<std::string_view> out;
    size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
        const size_t j = i;
        while (i < s.size() && s[i] != ' ' && s[i] != '\t') ++i;
        if (i > j) out.push_back(s.substr(j, i - j));
    }
    return out;
}

} // namespace fin
