#ifndef ZZ_LIBRARY_CORE_RANDOM_HPP
#define ZZ_LIBRARY_CORE_RANDOM_HPP

namespace zzlib {

namespace detail {

// SplitMix64 finalizer: a strong 64-bit mix, also used as the step of splitmix_rng.
constexpr std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

// A fresh seed on every call: the clock, the OS entropy source (when it works) and a counter,
// so two seeds taken in the same clock tick still differ. Unpredictable to anti-hash tests.
inline std::uint64_t random_seed() {
    static std::uint64_t counter = 0;
    std::uint64_t x = static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        std::random_device rd;
        x ^= static_cast<std::uint64_t>(rd()) << 32;
        x ^= static_cast<std::uint64_t>(rd());
    } catch (...) {}
    x ^= reinterpret_cast<std::uintptr_t>(&counter);
    return splitmix64(x + (++counter) * 0x9e3779b97f4a7c15ULL);
}

// 8-byte random generator for priorities and hashing; mt19937_64 would add 2.5 KB of state per object.
struct splitmix_rng {
    std::uint64_t state;

    splitmix_rng() : state(random_seed()) {}
    explicit splitmix_rng(std::uint64_t seed) : state(seed) {}

    void seed(std::uint64_t s) { state = s; }

    std::uint64_t operator()() {
        const std::uint64_t x = state;
        state += 0x9e3779b97f4a7c15ULL;
        return splitmix64(x);
    }
};

} // namespace detail

} // namespace zzlib

#endif // ZZ_LIBRARY_CORE_RANDOM_HPP
