#ifndef ZZ_LIBRARY_SEG_TREE_CORE_HPP
#define ZZ_LIBRARY_SEG_TREE_CORE_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

struct zkw {};
struct lazy {};
struct domain {};
#ifndef ZZ_LIBRARY_TAG_PERSISTENT
#define ZZ_LIBRARY_TAG_PERSISTENT
struct persistent {};  // Shared by dsu/core.hpp and seg_tree/core.hpp.
#endif
struct wavelet {};
using kth [[deprecated("zzlib: Segment_tree kind kth was renamed to wavelet")]] = wavelet;
struct beats {};
struct xy_plane {};
struct coverage {};

namespace detail {

template <class>
inline constexpr bool dependent_false_v = false;

// Non-negative GCD. Built-in integers use the binary algorithm: shifts and
// subtractions instead of division, several times faster than Euclid with %.
template <class T>
T seg_gcd(T left, T right) {
    if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(unsigned long long)) {
        using U = unsigned long long;
        U a = left < 0 ? U(0) - U(left) : U(left);
        U b = right < 0 ? U(0) - U(right) : U(right);
        if (!a) return T(b);
        if (!b) return T(a);
        int a_zeros = __builtin_ctzll(a);
        const int b_zeros = __builtin_ctzll(b);
        const int shift = a_zeros < b_zeros ? a_zeros : b_zeros;
        b >>= b_zeros;
        while (true) {
            a >>= a_zeros;
            const U difference = b - a;
            if (!difference) break;
            const long long signed_difference = static_cast<long long>(difference);
            a_zeros = __builtin_ctzll(difference);
            b = a < b ? a : b;
            a = static_cast<U>(signed_difference < 0 ? -signed_difference : signed_difference);
        }
        return T(b << shift);
    } else {
        if (left < T()) left = -left;
        if (right < T()) right = -right;
        while (right != T()) {
            T remainder = left % right;
            left = right;
            right = remainder;
        }
        return left;
    }
}

} // namespace detail

template <class T, class Type = zkw>
class Segment_tree {
    static_assert(detail::dependent_false_v<Type>, "zzlib::Segment_tree: unsupported segment tree type");
};

} // namespace zzlib

#endif // ZZ_LIBRARY_SEG_TREE_CORE_HPP
