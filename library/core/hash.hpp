#ifndef ZZ_LIBRARY_CORE_HASH_HPP
#define ZZ_LIBRARY_CORE_HASH_HPP

#include "random.hpp"

namespace zzlib {

namespace detail {

// Folds the hash x of one more field into h. Order-sensitive: (a, b) and (b, a) differ.
constexpr std::uint64_t hash_combine(std::uint64_t h, std::uint64_t x) {
    return splitmix64(h + x);
}

} // namespace detail

} // namespace zzlib

#endif // ZZ_LIBRARY_CORE_HASH_HPP
