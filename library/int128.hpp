#ifndef ZZ_LIBRARY_INT128_HPP
#define ZZ_LIBRARY_INT128_HPP

namespace zzlib {

using i128 = __int128_t;
using u128 = __uint128_t;

namespace detail {

inline bool parse_u128(const std::string& s, std::size_t pos, u128 limit, u128& res) {
    if (pos == s.size()) return false;

    u128 x = 0;
    for (; pos < s.size(); pos++) {
        if (s[pos] < '0' || s[pos] > '9') return false;

        int d = s[pos] - '0';
        if (x > (limit - d) / 10) return false;

        x = x * 10 + d;
    }

    res = x;
    return true;
}

}

}

namespace zzlib::detail {

// Digits are written from the back of a 41-byte buffer; returns the first used position.
inline char* format_u128(u128 x, char* end) {
    char* p = end;
    do {
        *--p = static_cast<char>('0' + static_cast<unsigned>(x % 10));
        x /= 10;
    } while (x);
    return p;
}

}

// One stream insertion per number, so std::setw pads the whole value.
inline std::ostream& operator<<(std::ostream& os, zzlib::u128 x) {
    char s[41];
    char* p = zzlib::detail::format_u128(x, s + 41);
    return os << std::string_view(p, static_cast<std::size_t>(s + 41 - p));
}

inline std::ostream& operator<<(std::ostream& os, zzlib::i128 x) {
    char s[41];
    const bool negative = x < 0;
    zzlib::u128 magnitude = negative ? zzlib::u128(0) - static_cast<zzlib::u128>(x) : static_cast<zzlib::u128>(x);
    char* p = zzlib::detail::format_u128(magnitude, s + 41);
    if (negative) *--p = '-';
    return os << std::string_view(p, static_cast<std::size_t>(s + 41 - p));
}

inline std::istream& operator>>(std::istream& is, zzlib::u128& x) {
    std::string s;
    if (!(is >> s)) return is;

    if (!s.empty() && s[0] == '+') s.erase(0, 1);

    zzlib::u128 res;
    if (!zzlib::detail::parse_u128(s, 0, ~zzlib::u128(0), res)) {
        is.setstate(std::ios::failbit);
        return is;
    }

    x = res;
    return is;
}

inline std::istream& operator>>(std::istream& is, zzlib::i128& x) {
    std::string s;
    if (!(is >> s)) return is;

    bool neg = !s.empty() && s[0] == '-';
    std::size_t pos = (!s.empty() && (neg || s[0] == '+')) ? 1 : 0;

    constexpr zzlib::i128 MAX = ((zzlib::i128(1) << 126) - 1) * 2 + 1;
    constexpr zzlib::u128 LIMIT = zzlib::u128(1) << 127;

    zzlib::u128 res;
    if (!zzlib::detail::parse_u128(s, pos, neg ? LIMIT : MAX, res)) {
        is.setstate(std::ios::failbit);
        return is;
    }

    if (neg) {
        x = res == LIMIT ? -MAX - 1 : -static_cast<zzlib::i128>(res);
    }
    else {
        x = static_cast<zzlib::i128>(res);
    }

    return is;
}

#endif
