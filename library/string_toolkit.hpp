#ifndef ZZ_LIBRARY_STRING_TOOLKIT_HPP
#define ZZ_LIBRARY_STRING_TOOLKIT_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

// Every function here takes a std::string or a std::vector of comparable values.

// ───────────── Prefix function / KMP ─────────────

// pi[i] = length of the longest proper prefix of s[0..i] that is also its suffix.
template<class S>
std::vector<int> prefix_function(const S& s) {
    const int n = static_cast<int>(s.size());
    std::vector<int> pi(static_cast<std::size_t>(n));
    for (int i = 1; i < n; ++i) {
        int k = pi[static_cast<std::size_t>(i - 1)];
        while (k > 0 && !(s[i] == s[k])) k = pi[static_cast<std::size_t>(k - 1)];
        if (s[i] == s[k]) ++k;
        pi[static_cast<std::size_t>(i)] = k;
    }
    return pi;
}

// ───────────── Z-function ─────────────

// z[i] = length of the longest common prefix of s and s[i..]; z[0] = n.
template<class S>
std::vector<int> z_function(const S& s) {
    const int n = static_cast<int>(s.size());
    std::vector<int> z(static_cast<std::size_t>(n));
    if (n == 0) return z;
    z[0] = n;
    for (int i = 1, l = 0, r = 0; i < n; ++i) {
        int k = i < r ? std::min(r - i, z[static_cast<std::size_t>(i - l)]) : 0;
        while (i + k < n && s[k] == s[i + k]) ++k;
        z[static_cast<std::size_t>(i)] = k;
        if (i + k > r) {
            l = i;
            r = i + k;
        }
    }
    return z;
}

// Starting positions of every (possibly overlapping) occurrence of pattern in text. O(n + m).
template<class S>
std::vector<int> find_all(const S& text, const S& pattern) {
    std::vector<int> result;
    const int n = static_cast<int>(text.size()), m = static_cast<int>(pattern.size());
    if (m == 0 || m > n) return result;
    const std::vector<int> pi = prefix_function(pattern);
    for (int i = 0, k = 0; i < n; ++i) {
        while (k > 0 && !(text[i] == pattern[k])) k = pi[static_cast<std::size_t>(k - 1)];
        if (text[i] == pattern[k]) ++k;
        if (k == m) {
            result.push_back(i - m + 1);
            k = pi[static_cast<std::size_t>(k - 1)];
        }
    }
    return result;
}

// So find_all(s, "abc") works with a string literal.
inline std::vector<int> find_all(const std::string& text, const std::string& pattern) {
    return find_all<std::string>(text, pattern);
}

// Smallest period p of s (s[i] == s[i + p] for all valid i); n if none is shorter.
template<class S>
int smallest_period(const S& s) {
    if (s.empty()) return 0;
    return static_cast<int>(s.size()) - prefix_function(s).back();
}

// ───────────── Rolling hash (mod 2^61 - 1, random base) ─────────────

// One 61-bit modulus: collision odds about n / 2^61 per comparison, and the random base
// (fixed per run) defeats anti-hash tests. Hashes from every instance are comparable.
class rolling_hash {
public:
    using hash_type = std::uint64_t;
    static constexpr hash_type MOD = (hash_type(1) << 61) - 1;

    static hash_type mul(hash_type a, hash_type b) {
        const __uint128_t p = static_cast<__uint128_t>(a) * b;
        hash_type r = static_cast<hash_type>(p >> 61) + (static_cast<hash_type>(p) & MOD);
        return r >= MOD ? r - MOD : r;
    }

    static hash_type add(hash_type a, hash_type b) {
        a += b;
        return a >= MOD ? a - MOD : a;
    }

    static hash_type base() {
        static const hash_type b = [] {
            std::mt19937_64 rng(static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
            return rng() % (MOD - (hash_type(1) << 20)) + (hash_type(1) << 20);
        }();
        return b;
    }

    // base^k, from a table shared by every instance.
    static hash_type power(std::size_t k) {
        static std::vector<hash_type> pw{1};
        while (pw.size() <= k) pw.push_back(mul(pw.back(), base()));
        return pw[k];
    }

    template<class T>
    static hash_type value_of(const T& c) {
        // +1 keeps value 0 distinct from "nothing", so "a" and "a\0" hash differently.
        return static_cast<hash_type>(static_cast<std::make_unsigned_t<std::conditional_t<std::is_integral_v<T>, T, long long>>>(c)) % MOD + 1;
    }

    // Hash of a whole sequence; equal to rolling_hash(s).get(0, n - 1).
    template<class S>
    static hash_type hash(const S& s) {
        hash_type h = 0;
        for (const auto& c : s) h = add(mul(h, base()), value_of(c));
        return h;
    }

    // Hash of the concatenation a + b, where b has length len_b.
    static hash_type concat(hash_type a, hash_type b, std::size_t len_b) {
        return add(mul(a, power(len_b)), b);
    }

    rolling_hash() = default;

    template<class S>
    explicit rolling_hash(const S& s) {
        init(s);
    }

    template<class S>
    void init(const S& s) {
        prefix_.assign(s.size() + 1, 0);
        for (std::size_t i = 0; i < s.size(); ++i) prefix_[i + 1] = add(mul(prefix_[i], base()), value_of(s[i]));
        power(s.size());
    }

    int size() const { return static_cast<int>(prefix_.size()) - 1; }

    // Hash of the closed range s[l..r]; 0 for an empty range (l = r + 1).
    hash_type get(int l, int r) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (l < 0 || r >= size() || l > r + 1) throw std::out_of_range("zzlib::rolling_hash: invalid range");
#endif
        const hash_type a = prefix_[static_cast<std::size_t>(r) + 1];
        const hash_type b = mul(prefix_[static_cast<std::size_t>(l)], power(static_cast<std::size_t>(r - l + 1)));
        return a >= b ? a - b : a + MOD - b;
    }

    bool same(int l1, int r1, int l2, int r2) const {
        return r1 - l1 == r2 - l2 && get(l1, r1) == get(l2, r2);
    }

    // Longest common prefix of the suffixes starting at i and j. O(log n).
    int lcp(int i, int j) const {
        int lo = 0, hi = size() - std::max(i, j);
        while (lo < hi) {
            const int mid = (lo + hi + 1) / 2;
            if (get(i, i + mid - 1) == get(j, j + mid - 1)) lo = mid;
            else hi = mid - 1;
        }
        return lo;
    }

private:
    std::vector<hash_type> prefix_{0};
};

// ───────────── Suffix array (SA-IS) and LCP (Kasai) ─────────────

namespace detail {

// Suffix array of s, whose values lie in [0, upper]. O(n + upper).
inline std::vector<int> sa_is(const std::vector<int>& s, int upper) {
    const int n = static_cast<int>(s.size());
    if (n == 0) return {};
    if (n == 1) return {0};
    if (n == 2) return s[0] < s[1] ? std::vector<int>{0, 1} : std::vector<int>{1, 0};

    std::vector<int> sa(static_cast<std::size_t>(n));
    std::vector<char> ls(static_cast<std::size_t>(n), 0);  // 1 = S-type
    for (int i = n - 2; i >= 0; --i) {
        ls[i] = s[i] == s[i + 1] ? ls[i + 1] : (s[i] < s[i + 1]);
    }
    std::vector<int> sum_l(static_cast<std::size_t>(upper) + 1), sum_s(static_cast<std::size_t>(upper) + 1);
    for (int i = 0; i < n; ++i) {
        if (!ls[i]) ++sum_s[s[i]];
        else ++sum_l[s[i] + 1];
    }
    for (int i = 0; i <= upper; ++i) {
        sum_s[i] += sum_l[i];
        if (i < upper) sum_l[i + 1] += sum_s[i];
    }

    std::vector<int> buf(static_cast<std::size_t>(upper) + 1);
    const auto induce = [&](const std::vector<int>& lms) {
        std::fill(sa.begin(), sa.end(), -1);
        std::copy(sum_s.begin(), sum_s.end(), buf.begin());
        for (int d : lms) {
            if (d == n) continue;
            sa[buf[s[d]]++] = d;
        }
        std::copy(sum_l.begin(), sum_l.end(), buf.begin());
        sa[buf[s[n - 1]]++] = n - 1;
        for (int i = 0; i < n; ++i) {
            const int v = sa[i];
            if (v >= 1 && !ls[v - 1]) sa[buf[s[v - 1]]++] = v - 1;
        }
        std::copy(sum_l.begin(), sum_l.end(), buf.begin());
        for (int i = n - 1; i >= 0; --i) {
            const int v = sa[i];
            if (v >= 1 && ls[v - 1]) sa[--buf[s[v - 1] + 1]] = v - 1;
        }
    };

    std::vector<int> lms_map(static_cast<std::size_t>(n) + 1, -1);
    int m = 0;
    for (int i = 1; i < n; ++i) {
        if (!ls[i - 1] && ls[i]) lms_map[i] = m++;
    }
    std::vector<int> lms;
    lms.reserve(static_cast<std::size_t>(m));
    for (int i = 1; i < n; ++i) {
        if (!ls[i - 1] && ls[i]) lms.push_back(i);
    }
    induce(lms);

    if (m) {
        std::vector<int> sorted_lms;
        sorted_lms.reserve(static_cast<std::size_t>(m));
        for (int v : sa) {
            if (lms_map[v] != -1) sorted_lms.push_back(v);
        }
        std::vector<int> rec_s(static_cast<std::size_t>(m));
        int rec_upper = 0;
        rec_s[lms_map[sorted_lms[0]]] = 0;
        for (int i = 1; i < m; ++i) {
            int l = sorted_lms[i - 1], r = sorted_lms[i];
            const int end_l = lms_map[l] + 1 < m ? lms[lms_map[l] + 1] : n;
            const int end_r = lms_map[r] + 1 < m ? lms[lms_map[r] + 1] : n;
            bool same = true;
            if (end_l - l != end_r - r) {
                same = false;
            } else {
                while (l < end_l && s[l] == s[r]) {
                    ++l;
                    ++r;
                }
                if (l == n || s[l] != s[r]) same = false;
            }
            if (!same) ++rec_upper;
            rec_s[lms_map[sorted_lms[i]]] = rec_upper;
        }
        const std::vector<int> rec_sa = sa_is(rec_s, rec_upper);
        for (int i = 0; i < m; ++i) sorted_lms[i] = lms[rec_sa[i]];
        induce(sorted_lms);
    }
    return sa;
}

} // namespace detail

// sa[k] = start of the k-th smallest suffix. O(n) for strings, O(n log n) for other values.
inline std::vector<int> suffix_array(const std::string& s) {
    std::vector<int> v(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) v[i] = static_cast<unsigned char>(s[i]);
    return detail::sa_is(v, 255);
}

template<class T>
std::vector<int> suffix_array(const std::vector<T>& s) {
    std::vector<T> keys(s);
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::vector<int> v(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        v[i] = static_cast<int>(std::lower_bound(keys.begin(), keys.end(), s[i]) - keys.begin());
    }
    return detail::sa_is(v, keys.empty() ? 0 : static_cast<int>(keys.size()) - 1);
}

// lcp[k] = longest common prefix of suffixes sa[k] and sa[k + 1]; length n - 1. O(n).
template<class S>
std::vector<int> lcp_array(const S& s, const std::vector<int>& sa) {
    const int n = static_cast<int>(s.size());
    if (n == 0) return {};
    std::vector<int> rank(static_cast<std::size_t>(n)), lcp(static_cast<std::size_t>(n - 1));
    for (int i = 0; i < n; ++i) rank[static_cast<std::size_t>(sa[static_cast<std::size_t>(i)])] = i;
    for (int i = 0, h = 0; i < n; ++i) {
        if (h > 0) --h;
        const int r = rank[static_cast<std::size_t>(i)];
        if (r == 0) {
            h = 0;
            continue;
        }
        const int j = sa[static_cast<std::size_t>(r - 1)];
        while (i + h < n && j + h < n && s[i + h] == s[j + h]) ++h;
        lcp[static_cast<std::size_t>(r - 1)] = h;
    }
    return lcp;
}

// Number of distinct non-empty substrings, from the suffix and LCP arrays. O(n).
template<class S>
long long count_distinct_substrings(const S& s) {
    const long long n = static_cast<long long>(s.size());
    long long total = n * (n + 1) / 2;
    for (int x : lcp_array(s, suffix_array(s))) total -= x;
    return total;
}

// ───────────── Palindromes (Manacher) ─────────────

// After an O(n) build: is_palindrome(l, r) in O(1), the longest palindrome around any
// center, and the longest palindromic substring overall.
class palindromes {
    // rad_[c] over the 2n - 1 centers: even c is the character c / 2, odd c is the gap
    // after character c / 2. rad_[c] is the length of the longest palindrome at that center.
    std::vector<int> rad_;
    int n_ = 0;

public:
    palindromes() = default;

    template<class S>
    explicit palindromes(const S& s) {
        init(s);
    }

    template<class S>
    void init(const S& s) {
        n_ = static_cast<int>(s.size());
        rad_.assign(n_ ? static_cast<std::size_t>(2 * n_ - 1) : 0, 0);
        if (!n_) return;
        // d[i] on the transformed string t of length m = 2n - 1, where t[2k] = s[k] and t[odd]
        // is a separator equal only to itself; d[i] = radius count including the center.
        const int m = 2 * n_ - 1;
        std::vector<int> d(static_cast<std::size_t>(m));
        const auto equal = [&](int a, int b) { return (a & 1) ? true : s[a >> 1] == s[b >> 1]; };
        for (int i = 0, l = 0, r = -1; i < m; ++i) {
            int k = i > r ? 1 : std::min(d[static_cast<std::size_t>(l + r - i)], r - i + 1);
            while (i - k >= 0 && i + k < m && equal(i - k, i + k)) ++k;
            d[static_cast<std::size_t>(i)] = k;
            if (i + k - 1 > r) {
                l = i - k + 1;
                r = i + k - 1;
            }
        }
        for (int i = 0; i < m; ++i) {
            // The palindrome in t spans [i - d + 1, i + d - 1]; count real characters in it.
            const int lo = i - d[static_cast<std::size_t>(i)] + 1, hi = i + d[static_cast<std::size_t>(i)] - 1;
            const int first = (lo + 1) / 2, last = hi / 2;
            rad_[static_cast<std::size_t>(i)] = std::max(0, last - first + 1);
        }
    }

    int size() const { return n_; }

    // Whether s[l..r] (closed) is a palindrome.
    bool is_palindrome(int l, int r) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (l < 0 || r >= n_ || l > r) throw std::out_of_range("zzlib::palindromes: invalid range");
#endif
        return rad_[static_cast<std::size_t>(l + r)] >= r - l + 1;
    }

    // Longest odd palindrome centered at character i.
    int odd_at(int i) const { return rad_[static_cast<std::size_t>(2 * i)]; }

    // Longest even palindrome whose center is the gap between i and i + 1.
    int even_at(int i) const { return rad_[static_cast<std::size_t>(2 * i + 1)]; }

    // {start, length} of a longest palindromic substring (the leftmost one); {0, 0} if empty.
    std::pair<int, int> longest() const {
        std::pair<int, int> best{0, 0};
        for (int c = 0; c < static_cast<int>(rad_.size()); ++c) {
            const int len = rad_[static_cast<std::size_t>(c)];
            const int start = (c + 1) / 2 - len / 2;
            if (len > best.second || (len == best.second && start < best.first)) best = {start, len};
        }
        return best;
    }

    // The 2n - 1 center lengths described above.
    const std::vector<int>& radii() const { return rad_; }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_STRING_TOOLKIT_HPP
