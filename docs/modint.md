# Modular Integers and Combinatorics

## Include and construct

Include `<bits/stdc++.h>` before the library. The extensionless header
`<modint>` includes `modint.hpp`.

```cpp
#include <bits/stdc++.h>
#include <modint>

using mint = zzlib::mint998;  // same as modint998244353

int main() {
    mint a = 5, b = -3;            // Any integer, negative or 128-bit, is reduced.
    mint c = (a + b) * a / 2 + 1;  // Integers mix freely with mint.
    std::cout << c.pow(10) << '\n';

    zzlib::combination<mint> comb;
    mint ways = comb.C(100000, 500);  // Tables grow on demand.
}
```

## Types

| Type | Description |
| --- | --- |
| `static_modint<MOD>` | Compile-time modulus, `1 <= MOD <= 2^31`. |
| `modint998244353` / `modint1000000007` | The two common moduli; `mint998` / `mint107` are short names for them. |
| `dynamic_modint<Id>` | Run-time modulus set with `dynamic_modint<Id>::set_mod(m)` (default `998244353`). Different `Id` values keep independent moduli. |
| `combination<Mint>` | Factorials, inverse factorials and binomials over any of the types above. |

All are in `zzlib`. Define `LOCAL` or `ZZ_LIBRARY_DEBUG` to make `inv()`
and division throw `std::domain_error` when no inverse exists.

## modint methods

| Method | Description | Complexity |
| --- | --- | --- |
| `mint(x)` | Reduce any integer `x` (including `__int128`) into `[0, mod)`. | `O(1)` |
| `mint::raw(v)` | Build from `v` already in `[0, mod)` without reducing. | `O(1)` |
| `val()` | The value in `[0, mod)`. | `O(1)` |
| `+ - * /`, `+= -= *= /=`, `++ --`, unary `-` | Modular arithmetic; either operand may be a plain integer. | `O(1)`, `/` is `O(log mod)` |
| `== !=` | Compare values. | `O(1)` |
| `pow(e)` | `x^e`; a negative `e` uses the inverse. | `O(log e)` |
| `inv()` | Inverse by extended Euclid, so a composite modulus works when `gcd(x, mod) = 1`. | `O(log mod)` |
| `mint::mod()` | The modulus. | `O(1)` |
| `<<` / `>>` | Stream output / input; `debug(x)` prints the value. | |

## combination methods

`combination<Mint> comb;` starts empty and doubles its tables whenever a call
needs a larger `n`. `combination<Mint> comb(n)` or `comb.reserve(n)` builds up
to `n` at once. Results are valid while `n < mod`, as for any prime modulus.

| Method | Description | Complexity |
| --- | --- | --- |
| `fact(n)` / `inv_fact(n)` | `n!` and `1 / n!`; `0` for negative `n`. | Amortized `O(1)` |
| `inv(n)` | `1 / n` for `n >= 1`, read from the tables. | Amortized `O(1)` |
| `C(n, k)` | Binomial coefficient; `0` when `k < 0` or `k > n`. | Amortized `O(1)` |
| `P(n, k)` | `n! / (n - k)!`. | Amortized `O(1)` |
| `H(n, k)` | Multisets of size `k` from `n` kinds: `C(n + k - 1, k)`. | Amortized `O(1)` |
| `catalan(n)` | Catalan number. | Amortized `O(1)` |
| `multinomial({k1, k2, ...})` | `(k1 + k2 + ...)! / (k1! k2! ...)`. | `O(count)` |
