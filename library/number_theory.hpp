#ifndef ZZ_LIBRARY_NUMBER_THEORY_HPP
#define ZZ_LIBRARY_NUMBER_THEORY_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

// ───────────── Linear sieve ─────────────

// Smallest prime factor of every number in [0, n] in O(n); factorization of any x <= n
// then takes O(number of prime factors).
class sieve {
    std::vector<int> spf_;  // spf_[x] = smallest prime factor of x (0 for 0 and 1)
    std::vector<int> primes_;

public:
    sieve() = default;
    explicit sieve(int n) { init(n); }

    void init(int n) {
        if (n < 1) n = 1;
        spf_.assign(static_cast<std::size_t>(n) + 1, 0);
        primes_.clear();
        for (int i = 2; i <= n; ++i) {
            if (spf_[static_cast<std::size_t>(i)] == 0) {
                spf_[static_cast<std::size_t>(i)] = i;
                primes_.push_back(i);
            }
            const int limit = spf_[static_cast<std::size_t>(i)];
            for (int p : primes_) {
                if (p > limit || static_cast<long long>(p) * i > n) break;
                spf_[static_cast<std::size_t>(p) * static_cast<std::size_t>(i)] = p;
            }
        }
    }

    int limit() const { return static_cast<int>(spf_.size()) - 1; }
    const std::vector<int>& primes() const { return primes_; }

    bool is_prime(int x) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (x < 0 || x > limit()) throw std::out_of_range("zzlib::sieve: value outside the sieved range");
#endif
        return x >= 2 && spf_[static_cast<std::size_t>(x)] == x;
    }

    int spf(int x) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (x < 2 || x > limit()) throw std::out_of_range("zzlib::sieve: spf needs 2 <= x <= n");
#endif
        return spf_[static_cast<std::size_t>(x)];
    }

    // Prime factorization as (prime, exponent) pairs in ascending order; empty for x = 1.
    std::vector<std::pair<int, int>> factorize(int x) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (x < 1 || x > limit()) throw std::out_of_range("zzlib::sieve: factorize needs 1 <= x <= n");
#endif
        std::vector<std::pair<int, int>> result;
        while (x > 1) {
            const int p = spf_[static_cast<std::size_t>(x)];
            int e = 0;
            while (x % p == 0) {
                x /= p;
                ++e;
            }
            result.emplace_back(p, e);
        }
        return result;
    }

    // All divisors of x in ascending order.
    std::vector<int> divisors(int x) const {
        std::vector<int> result{1};
        for (auto [p, e] : factorize(x)) {
            const std::size_t m = result.size();
            int pk = 1;
            for (int k = 0; k < e; ++k) {
                pk *= p;
                for (std::size_t i = 0; i < m; ++i) result.push_back(result[i] * pk);
            }
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    // Euler's totient and the Mobius function of a single x <= n.
    int phi(int x) const {
        int result = x;
        for (auto [p, e] : factorize(x)) result -= result / p;
        return result;
    }

    int mobius(int x) const {
        int result = 1;
        for (auto [p, e] : factorize(x)) {
            if (e > 1) return 0;
            result = -result;
        }
        return result;
    }
};

// ───────────── Modular arithmetic on 64-bit values ─────────────

inline std::uint64_t mul_mod(std::uint64_t a, std::uint64_t b, std::uint64_t m) {
    return static_cast<std::uint64_t>(static_cast<__uint128_t>(a) * b % m);
}

// a^e mod m for any m >= 1.
inline std::uint64_t pow_mod(std::uint64_t a, std::uint64_t e, std::uint64_t m) {
    std::uint64_t result = 1 % m;
    a %= m;
    for (; e; e >>= 1, a = mul_mod(a, a, m)) {
        if (e & 1) result = mul_mod(result, a, m);
    }
    return result;
}

// Returns {g, x, y} with a*x + b*y = g = gcd(a, b) (g >= 0).
inline std::tuple<long long, long long, long long> ext_gcd(long long a, long long b) {
    long long old_r = a, r = b, old_x = 1, x = 0, old_y = 0, y = 1;
    while (r != 0) {
        const long long q = old_r / r;
        long long t = old_r - q * r; old_r = r; r = t;
        t = old_x - q * x; old_x = x; x = t;
        t = old_y - q * y; old_y = y; y = t;
    }
    if (old_r < 0) return {-old_r, -old_x, -old_y};
    return {old_r, old_x, old_y};
}

// Inverse of a modulo m in [0, m), or -1 when gcd(a, m) != 1.
inline long long inv_mod(long long a, long long m) {
    a %= m;
    if (a < 0) a += m;
    auto [g, x, y] = ext_gcd(a, m);
    (void)y;
    if (g != 1) return m == 1 ? 0 : -1;
    x %= m;
    return x < 0 ? x + m : x;
}

// Chinese remainder theorem: x = r[i] (mod m[i]) for every i, all m[i] >= 1.
// Returns {x, lcm} with 0 <= x < lcm, or {0, 0} when there is no solution.
// The lcm must fit in a signed 64-bit integer.
inline std::pair<long long, long long> crt(const std::vector<long long>& r, const std::vector<long long>& m) {
#ifdef ZZ_LIBRARY_DEBUG
    if (r.size() != m.size()) throw std::invalid_argument("zzlib::crt: r and m differ in length");
#endif
    long long x = 0, l = 1;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const long long mi = m[i];
        long long ri = r[i] % mi;
        if (ri < 0) ri += mi;
        auto [g, p, q] = ext_gcd(l, mi);
        (void)q;
        const long long diff = ri - x;
        if (diff % g != 0) return {0, 0};
        const long long step = mi / g;
        // t = diff / g * p (mod step), so x + l * t solves both congruences.
        __int128_t t = static_cast<__int128_t>(diff / g) % step * (p % step) % step;
        if (t < 0) t += step;
        const __int128_t next_l = static_cast<__int128_t>(l) * step;
        __int128_t next_x = (static_cast<__int128_t>(x) + static_cast<__int128_t>(l) * t) % next_l;
        if (next_x < 0) next_x += next_l;
        x = static_cast<long long>(next_x);
        l = static_cast<long long>(next_l);
    }
    return {x, l};
}

// ───────────── Primality and factorization of 64-bit numbers ─────────────

// Deterministic Miller-Rabin for every 64-bit n.
inline bool is_prime(std::uint64_t n) {
    if (n < 2) return false;
    for (std::uint64_t p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0) return n == p;
    }
    if (n < 41 * 41) return true;
    std::uint64_t d = n - 1;
    const int s = __builtin_ctzll(d);
    d >>= s;
    for (std::uint64_t a : {2ULL, 325ULL, 9375ULL, 28178ULL, 450775ULL, 9780504ULL, 1795265022ULL}) {
        a %= n;
        if (a == 0) continue;
        std::uint64_t x = pow_mod(a, d, n);
        if (x == 1 || x == n - 1) continue;
        bool composite = true;
        for (int i = 1; i < s; ++i) {
            x = mul_mod(x, x, n);
            if (x == n - 1) {
                composite = false;
                break;
            }
        }
        if (composite) return false;
    }
    return true;
}

namespace detail {

// Brent's variant of Pollard's rho with batched gcds. n must be odd and composite.
inline std::uint64_t pollard_rho(std::uint64_t n) {
    static std::mt19937_64 rng(0x9e3779b97f4a7c15ULL);
    const std::uint64_t batch = 128;
    while (true) {
        const std::uint64_t c = rng() % (n - 1) + 1;
        // x^2 + c mod n without overflow: n may exceed 2^63, so the plain sum can wrap.
        const auto f = [&](std::uint64_t x) {
            std::uint64_t r = mul_mod(x, x, n) + c;
            if (r < c || r >= n) r -= n;
            return r;
        };
        std::uint64_t y = rng() % n, x = y, ys = y, q = 1, g = 1;
        for (std::uint64_t r = 1; g == 1; r <<= 1) {
            x = y;
            for (std::uint64_t i = 0; i < r; ++i) y = f(y);
            for (std::uint64_t k = 0; k < r && g == 1; k += batch) {
                ys = y;
                for (std::uint64_t i = 0; i < batch && i < r - k; ++i) {
                    y = f(y);
                    q = mul_mod(q, x > y ? x - y : y - x, n);
                }
                g = std::gcd(q, n);
            }
        }
        if (g == n) {
            // The batch overshot: replay it one step at a time.
            do {
                ys = f(ys);
                g = std::gcd(x > ys ? x - ys : ys - x, n);
            } while (g == 1);
        }
        if (g != n) return g;
    }
}

inline void factor_into(std::uint64_t n, std::vector<std::uint64_t>& out) {
    if (n == 1) return;
    if (is_prime(n)) {
        out.push_back(n);
        return;
    }
    const std::uint64_t d = pollard_rho(n);
    factor_into(d, out);
    factor_into(n / d, out);
}

} // namespace detail

// Prime factors of n with multiplicity, ascending. factor(12) = {2, 2, 3}; factor(1) = {}.
inline std::vector<std::uint64_t> factor(std::uint64_t n) {
    std::vector<std::uint64_t> result;
    if (n == 0) return result;
    // Trial division by small primes first: cheap and leaves rho only hard cases.
    for (std::uint64_t p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        while (n % p == 0) {
            result.push_back(p);
            n /= p;
        }
    }
    detail::factor_into(n, result);
    std::sort(result.begin(), result.end());
    return result;
}

// Prime factorization as (prime, exponent) pairs, ascending.
inline std::vector<std::pair<std::uint64_t, int>> factorize(std::uint64_t n) {
    std::vector<std::pair<std::uint64_t, int>> result;
    for (std::uint64_t p : factor(n)) {
        if (!result.empty() && result.back().first == p) ++result.back().second;
        else result.emplace_back(p, 1);
    }
    return result;
}

// All divisors of n >= 1, ascending.
inline std::vector<std::uint64_t> divisors(std::uint64_t n) {
    std::vector<std::uint64_t> result{1};
    for (auto [p, e] : factorize(n)) {
        const std::size_t m = result.size();
        std::uint64_t pk = 1;
        for (int k = 0; k < e; ++k) {
            pk *= p;
            for (std::size_t i = 0; i < m; ++i) result.push_back(result[i] * pk);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

// Euler's totient of any 64-bit n >= 1.
inline std::uint64_t euler_phi(std::uint64_t n) {
    std::uint64_t result = n;
    for (auto [p, e] : factorize(n)) {
        (void)e;
        result -= result / p;
    }
    return result;
}

// Smallest primitive root modulo a prime p.
inline std::uint64_t primitive_root(std::uint64_t p) {
    if (p == 2) return 1;
    const auto fs = factorize(p - 1);
    for (std::uint64_t g = 2;; ++g) {
        bool ok = true;
        for (auto [q, e] : fs) {
            (void)e;
            if (pow_mod(g, (p - 1) / q, p) == 1) {
                ok = false;
                break;
            }
        }
        if (ok) return g;
    }
}

} // namespace zzlib

#endif // ZZ_LIBRARY_NUMBER_THEORY_HPP
