#ifndef ZZ_LIBRARY_MODINT_HPP
#define ZZ_LIBRARY_MODINT_HPP

#include "core/config.hpp"
#include "core/hash.hpp"
#include "core/traits.hpp"

namespace zzlib {

namespace detail {

// Inverse of a modulo m by the extended Euclidean algorithm; works for any m when gcd(a, m) = 1.
inline std::uint32_t mod_inverse_u32(std::uint32_t a, std::uint32_t m) {
    std::int64_t old_r = a, r = m, old_s = 1, s = 0;
    while (r) {
        const std::int64_t q = old_r / r;
        std::int64_t t = old_r - q * r; old_r = r; r = t;
        t = old_s - q * s; old_s = s; s = t;
    }
#ifdef ZZ_LIBRARY_DEBUG
    if (old_r != 1) throw std::domain_error("zzlib::modint: value has no inverse for this modulus");
#endif
    old_s %= static_cast<std::int64_t>(m);
    if (old_s < 0) old_s += m;
    return static_cast<std::uint32_t>(old_s);
}

// Reduces any built-in integer (including __int128) into [0, m).
template<class I>
std::uint32_t reduce_integer(I x, std::uint32_t m) {
    // Work in a type of at least 64 bits: casting m to a narrow I (short, char) would truncate it.
    if constexpr (is_signed_integer_v<I>) {
        using W = std::conditional_t<(sizeof(I) > 8), __int128_t, long long>;
        W r = static_cast<W>(x) % static_cast<W>(m);
        if (r < 0) r += static_cast<W>(m);
        return static_cast<std::uint32_t>(r);
    } else {
        using W = std::conditional_t<(sizeof(I) > 8), __uint128_t, unsigned long long>;
        return static_cast<std::uint32_t>(static_cast<W>(x) % m);
    }
}

} // namespace detail

// CRTP base: Derived supplies static mod() and stores the value in v_.
template<class Derived>
class modint_base {
protected:
    std::uint32_t v_ = 0;

    static std::uint32_t umod() { return Derived::mod(); }

    static Derived raw_value(std::uint32_t v) {
        Derived x;
        x.v_ = v;
        return x;
    }

public:
    modint_base() = default;

    template<class I, std::enable_if_t<detail::is_integer_v<I>, int> = 0>
    modint_base(I x) : v_(detail::reduce_integer(x, umod())) {}

    // Build from a value already in [0, mod) without reducing it.
    static Derived raw(std::uint32_t v) { return raw_value(v); }

    std::uint32_t val() const { return v_; }
    explicit operator std::uint32_t() const { return v_; }
    explicit operator int() const { return static_cast<int>(v_); }
    explicit operator long long() const { return static_cast<long long>(v_); }
    explicit operator bool() const { return v_ != 0; }

    Derived& operator+=(const Derived& o) {
        v_ += o.v_;
        if (v_ >= umod()) v_ -= umod();
        return static_cast<Derived&>(*this);
    }
    Derived& operator-=(const Derived& o) {
        v_ += umod() - o.v_;
        if (v_ >= umod()) v_ -= umod();
        return static_cast<Derived&>(*this);
    }
    Derived& operator*=(const Derived& o) {
        v_ = static_cast<std::uint32_t>(static_cast<std::uint64_t>(v_) * o.v_ % umod());
        return static_cast<Derived&>(*this);
    }
    Derived& operator/=(const Derived& o) { return *this *= o.inv(); }

    Derived& operator++() { if (++v_ == umod()) v_ = 0; return static_cast<Derived&>(*this); }
    Derived& operator--() { if (v_ == 0) v_ = umod(); --v_; return static_cast<Derived&>(*this); }
    Derived operator++(int) { Derived r = static_cast<Derived&>(*this); ++*this; return r; }
    Derived operator--(int) { Derived r = static_cast<Derived&>(*this); --*this; return r; }

    Derived operator+() const { return static_cast<const Derived&>(*this); }
    Derived operator-() const { return raw_value(v_ ? umod() - v_ : 0); }

    // Any integer operand converts implicitly, so m + 1 and 2 * m both work.
    friend Derived operator+(Derived a, const Derived& b) { return a += b; }
    friend Derived operator-(Derived a, const Derived& b) { return a -= b; }
    friend Derived operator*(Derived a, const Derived& b) { return a *= b; }
    friend Derived operator/(Derived a, const Derived& b) { return a /= b; }
    friend bool operator==(const Derived& a, const Derived& b) { return a.v_ == b.v_; }
    friend bool operator!=(const Derived& a, const Derived& b) { return a.v_ != b.v_; }

    // Negative exponents use the inverse.
    Derived pow(long long e) const {
        Derived base = static_cast<const Derived&>(*this);
        if (e < 0) {
            base = base.inv();
            e = -e;
        }
        Derived result = raw_value(1 % umod());
        for (; e; e >>= 1, base *= base) {
            if (e & 1) result *= base;
        }
        return result;
    }

    Derived inv() const { return raw_value(detail::mod_inverse_u32(v_, umod())); }

    friend std::ostream& operator<<(std::ostream& os, const Derived& x) { return os << x.v_; }
    friend std::istream& operator>>(std::istream& is, Derived& x) {
        long long t;
        if (is >> t) x = Derived(t);
        return is;
    }
};

template<std::uint32_t MOD>
class static_modint : public modint_base<static_modint<MOD>> {
    static_assert(MOD >= 1 && MOD <= (1u << 31), "zzlib::static_modint: modulus must be in [1, 2^31]");
    using base = modint_base<static_modint<MOD>>;
    friend base;

public:
    using base::base;
    static constexpr std::uint32_t mod() { return MOD; }
};

// Modulus chosen at run time: dynamic_modint<>::set_mod(m). Id separates independent moduli.
template<int Id = 0>
class dynamic_modint : public modint_base<dynamic_modint<Id>> {
    using base = modint_base<dynamic_modint<Id>>;
    friend base;
    static inline std::uint32_t mod_ = 998244353;

public:
    using base::base;
    static std::uint32_t mod() { return mod_; }
    static void set_mod(std::uint32_t m) {
#ifdef ZZ_LIBRARY_DEBUG
        if (m < 1 || m > (1u << 31)) throw std::invalid_argument("zzlib::dynamic_modint: modulus must be in [1, 2^31]");
#endif
        mod_ = m;
    }
};

using modint998244353 = static_modint<998244353>;
using modint1000000007 = static_modint<1000000007>;
using mint998 = modint998244353;   // short names
using mint107 = modint1000000007;

// Factorials, inverse factorials and binomials over a modint type. Tables grow on demand,
// doubling each time, so any n can be asked for without sizing anything up front.
// Valid while n < mod (factorials vanish past that), as for any prime modulus.
template<class Mint>
class combination {
    std::vector<Mint> fact_{Mint(1)};
    std::vector<Mint> inv_fact_{Mint(1)};

    void ensure(std::size_t n) {
        if (n < fact_.size()) return;
        std::size_t m = fact_.size();
        std::size_t target = std::max(n + 1, m * 2);
        // n! is 0 from n = mod on, so inv_fact must start below mod: past it the
        // inverse of 0 would make the whole new batch 0. Entries at or past mod stay 0.
        const std::size_t mod = static_cast<std::size_t>(Mint::mod());
        if (target > mod && n < mod) target = mod;
        fact_.resize(target);
        inv_fact_.resize(target);
        for (std::size_t i = m; i < target; ++i) fact_[i] = fact_[i - 1] * Mint(i);
        const std::size_t top = std::min(target, mod);  // inv_fact_ is filled below top only.
        if (top <= m) return;
        inv_fact_[top - 1] = fact_[top - 1].inv();
        for (std::size_t i = top - 1; i > m; --i) inv_fact_[i - 1] = inv_fact_[i] * Mint(i);
    }

public:
    combination() = default;
    explicit combination(std::size_t n) { ensure(n); }

    // Precompute up to n now, so later calls never reallocate.
    void reserve(std::size_t n) { ensure(n); }

    Mint fact(long long n) {
        if (n < 0) return Mint(0);
        ensure(static_cast<std::size_t>(n));
        return fact_[static_cast<std::size_t>(n)];
    }

    Mint inv_fact(long long n) {
        if (n < 0) return Mint(0);
        ensure(static_cast<std::size_t>(n));
        return inv_fact_[static_cast<std::size_t>(n)];
    }

    // 1 / n for n >= 1, from the tables (no extended Euclid per call).
    Mint inv(long long n) {
        ensure(static_cast<std::size_t>(n));
        return inv_fact_[static_cast<std::size_t>(n)] * fact_[static_cast<std::size_t>(n - 1)];
    }

    // n choose k; 0 when k < 0 or k > n.
    Mint C(long long n, long long k) {
        if (k < 0 || k > n || n < 0) return Mint(0);
        ensure(static_cast<std::size_t>(n));
        return fact_[static_cast<std::size_t>(n)] * inv_fact_[static_cast<std::size_t>(k)] * inv_fact_[static_cast<std::size_t>(n - k)];
    }

    // Ordered selections: n! / (n - k)!.
    Mint P(long long n, long long k) {
        if (k < 0 || k > n || n < 0) return Mint(0);
        ensure(static_cast<std::size_t>(n));
        return fact_[static_cast<std::size_t>(n)] * inv_fact_[static_cast<std::size_t>(n - k)];
    }

    // Multisets of size k from n kinds: C(n + k - 1, k). H(0, 0) = 1.
    Mint H(long long n, long long k) {
        if (n == 0 && k == 0) return Mint(1);
        if (n <= 0 || k < 0) return Mint(0);
        return C(n + k - 1, k);
    }

    // Catalan number: C(2n, n) / (n + 1).
    Mint catalan(long long n) {
        if (n < 0) return Mint(0);
        return C(2 * n, n) - C(2 * n, n + 1);
    }

    // Multinomial: (sum ks)! / prod(k!).
    Mint multinomial(const std::vector<long long>& ks) {
        long long total = 0;
        for (long long k : ks) {
            if (k < 0) return Mint(0);
            total += k;
        }
        Mint result = fact(total);
        for (long long k : ks) result *= inv_fact_[static_cast<std::size_t>(k)];
        return result;
    }
};

} // namespace zzlib

// Lets modints be keys of zzlib::hash_map, std::unordered_map and std::unordered_set.
namespace std {

template<std::uint32_t MOD>
struct hash<zzlib::static_modint<MOD>> {
    size_t operator()(zzlib::static_modint<MOD> x) const { return static_cast<size_t>(zzlib::detail::splitmix64(x.val())); }
};

template<int Id>
struct hash<zzlib::dynamic_modint<Id>> {
    size_t operator()(zzlib::dynamic_modint<Id> x) const { return static_cast<size_t>(zzlib::detail::splitmix64(x.val())); }
};

} // namespace std

#endif // ZZ_LIBRARY_MODINT_HPP
