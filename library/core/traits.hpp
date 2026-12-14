#ifndef ZZ_LIBRARY_CORE_TRAITS_HPP
#define ZZ_LIBRARY_CORE_TRAITS_HPP

namespace zzlib {

template<class T> struct Complex;  // complex_number.hpp

namespace detail {

// std::is_integral_v is false for __int128 under -std=c++17 (true only with gnu++17), so the
// library asks these instead whenever a 128-bit integer should count as an integer.
template<class T>
inline constexpr bool is_int128_v =
    std::is_same_v<std::remove_cv_t<T>, __int128_t> || std::is_same_v<std::remove_cv_t<T>, __uint128_t>;

// std::is_integral_v plus the 128-bit integers.
template<class T>
inline constexpr bool is_integer_v = std::is_integral_v<T> || is_int128_v<T>;

template<class T>
inline constexpr bool is_signed_integer_v =
    (std::is_integral_v<T> && std::is_signed_v<T>) || std::is_same_v<std::remove_cv_t<T>, __int128_t>;

template<class T> struct is_complex : std::false_type {};
template<class T> struct is_complex<Complex<T>> : std::true_type {};

template<class T>
inline constexpr bool is_complex_v = is_complex<std::remove_cv_t<T>>::value;

// Scalar behind a number: T itself, or U for Complex<U>.
template<class T> struct real_type { using type = T; };
template<class T> struct real_type<Complex<T>> { using type = T; };

template<class T>
using real_type_t = typename real_type<std::remove_cv_t<T>>::type;

// Floating point, or a Complex of floating point: values that need an epsilon and a pivot by abs().
template<class T>
inline constexpr bool is_floating_like_v =
    std::is_floating_point_v<T> || (is_complex_v<T> && std::is_floating_point_v<real_type_t<T>>);

} // namespace detail

} // namespace zzlib

#endif // ZZ_LIBRARY_CORE_TRAITS_HPP
