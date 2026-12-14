# Number Theory

## Include

Include `<bits/stdc++.h>` before the library. The extensionless header
`<number_theory>` includes `number_theory.hpp`. Everything is in `zzlib`.

```cpp
#include <bits/stdc++.h>
#include <number_theory>

int main() {
    zzlib::sieve sv(1000000);
    auto f = sv.factorize(360);                         // {{2,3},{3,2},{5,1}}
    bool p = zzlib::is_prime(998244353);           // Any 64-bit number.
    auto g = zzlib::factorize(600851475143ULL);    // Pollard rho.
    auto [x, l] = zzlib::crt({2, 3}, {3, 5});      // x = 8, l = 15
}
```

## Linear sieve

`sieve sv(n)` stores the smallest prime factor of every number in `[0, n]`.
Define `LOCAL` or `ZZ_LIBRARY_DEBUG` to make out-of-range arguments throw
`std::out_of_range`.

| Method | Description | Complexity |
| --- | --- | --- |
| `sieve(n)` / `init(n)` | Sieve `[0, n]`. | `O(n)` |
| `primes()` | All primes up to `n`, ascending. | `O(1)` |
| `is_prime(x)` | Whether `x` is prime, `0 <= x <= n`. | `O(1)` |
| `spf(x)` | Smallest prime factor, `2 <= x <= n`. | `O(1)` |
| `factorize(x)` | `(prime, exponent)` pairs, ascending; empty for `1`. | `O(log x)` |
| `divisors(x)` | All divisors, ascending. | `O(d(x) log d(x))` |
| `phi(x)` / `mobius(x)` | Euler's totient / Mobius function of one `x`. | `O(log x)` |
| `limit()` | The `n` it was built with. | `O(1)` |

## 64-bit functions

| Function | Description | Complexity |
| --- | --- | --- |
| `is_prime(n)` | Deterministic Miller-Rabin, correct for every 64-bit `n`. | `O(log n)` |
| `factor(n)` | Prime factors with multiplicity, ascending: `factor(12) = {2, 2, 3}`. | About `O(n^{1/4})` expected |
| `factorize(n)` | `(prime, exponent)` pairs, ascending. | Same as `factor` |
| `divisors(n)` | All divisors of `n >= 1`, ascending. | `factor` + `O(d(n) log d(n))` |
| `euler_phi(n)` | Euler's totient. | Same as `factor` |
| `primitive_root(p)` | Smallest primitive root modulo prime `p`. | Usually a few `pow_mod` calls |
| `mul_mod(a, b, m)` / `pow_mod(a, e, m)` | 64-bit modular multiply / power through `__int128`. | `O(1)` / `O(log e)` |
| `ext_gcd(a, b)` | `{g, x, y}` with `a*x + b*y = g = gcd(a, b) >= 0`. | `O(log)` |
| `inv_mod(a, m)` | Inverse in `[0, m)`, or `-1` when `gcd(a, m) != 1`. | `O(log m)` |
| `crt(r, m)` | Solve `x = r[i] (mod m[i])`; returns `{x, lcm}` with `0 <= x < lcm`, or `{0, 0}` with no solution. Moduli need not be coprime; the lcm must fit in `long long`. | `O(k log)` |

`factor` divides out primes below 40 first, then uses Brent's Pollard rho with
batched gcds. Its random choices use a fixed seed, so runs are reproducible.
