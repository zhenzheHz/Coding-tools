# Complex Numbers

## Include and construct

Include `<bits/stdc++.h>` before the library. The extensionless header
`<complex_number>` includes `complex_number.hpp`. The header is not named
`<complex>` because that would shadow the standard header on the `-I` path.

```cpp
#include <bits/stdc++.h>
#include <complex_number>
using namespace std;
using zzlib::Complex;
using zzlib::cd;

int main() {
    auto z = 3 + 4_j;              // Python: 3 + 4j
    cd w(1.5, -2);                 // complex(1.5, -2)
    cout << z * w << ' ' << abs(z) << ' ' << pow(z, 3) << '\n';
    // (12.5+0j) 5 (-117+44j)
}
```

## Template parameter and namespace

The public type is `zzlib::Complex<T>`, where `T` is any integer or
floating-point type. `zzlib::cd` is `Complex<double>`, which matches
Python's `complex`. The `_j` literal, `std::hash`, and every function below
work without `using namespace zzlib`: the functions are found through
argument-dependent lookup, so `abs(z)` works even after `using namespace std`.

Integer `T` (Gaussian integers) supports construction, `+`, `-`, `*`,
integer `pow`, `norm`, `conjugate`, comparison, hashing, and text I/O.
Operations that need floating point (`/`, `abs`, `phase`, `exp`, ...) fail
to compile for integer `T` instead of silently converting.

## Python to C++

| Python | C++ | Notes |
| --- | --- | --- |
| `complex(3, 4)` | `cd(3, 4)` / `Complex(3.0, 4.0)` | Missing parts default to `0`. `Complex(1, 2)` deduces `Complex<int>`. |
| `4j`, `1.5j`, `1j` | `4_j`, `1.5_j`, `1_j` | Always `Complex<double>`. |
| `complex("1+2j")` | `cd("1+2j")` | Explicit; throws `std::invalid_argument` on malformed text. |
| `z.real`, `z.imag` | `z.real`, `z.imag` | Public members; assignable. |
| `z.conjugate()` | `z.conjugate()` | |
| `+ - * /` | `+ - * /` and `+= -= *= /=` | Either side may be a `T` scalar. See [Performance](#performance) for how `/` is computed. |
| `a ** n` | `pow(a, n)` | Integer `n`: fast power (exact for integer `T`). |
| `a ** x`, `a ** b` | `pow(a, x)`, `pow(a, b)`, `pow(2, b)` | CPython's formula. |
| `abs(z)` | `abs(z)` | `sqrt(norm(z))`, or `hypot` when the squares would under/overflow. |
| — | `norm(z)` | `real² + imag²`, no square root; works for integer `T`. |
| `==`, `!=` | `==`, `!=` | Also against a scalar. No `<`, like Python. |
| `bool(z)` | `if (z)` / `bool(z)` | Explicit conversion. |
| `str(z)`, `print(z)` | `str(z)`, `cout << z` | Same text as Python's `repr`. |
| `hash(z)` | `std::hash<Complex<T>>` | Usable as an `unordered_map` / `unordered_set` key. |
| `x, y = z.real, z.imag` | `auto [x, y] = z;` | Structured binding. |

## `cmath` functions

| Python | C++ |
| --- | --- |
| `cmath.phase(z)` | `phase(z)` |
| `cmath.polar(z)` | `polar(z)` → `std::pair{r, phi}` |
| `cmath.rect(r, phi)` | `zzlib::rect(r, phi)` / `cd::rect(r, phi)` |
| `cmath.exp`, `log`, `log10`, `sqrt` | `exp(z)`, `log(z)`, `log(z, base)`, `log10(z)`, `sqrt(z)` |
| `sin`, `cos`, `tan`, `asin`, `acos`, `atan` | same names |
| `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh` | same names |
| `isnan`, `isinf`, `isfinite` | same names |
| `cmath.isclose(a, b, rel_tol=1e-9, abs_tol=0)` | `isclose(a, b, rel_tol = 1e-9, abs_tol = 0)` |

The transcendental functions use `std::complex<T>`, so they share Python's
branch cuts but can differ from Python in the last bit. Python raises
`ValueError` for poles such as `atanh(1)`; this library returns the IEEE
result (`inf`) instead.

## Errors

Define `LOCAL` or `ZZ_LIBRARY_DEBUG` to turn on the checks marked *debug*.
Without them those checks are compiled out, so the hot paths carry no
branches, and the operation returns the IEEE result instead.

| Situation | Python | C++ (debug) | C++ (release) |
| --- | --- | --- | --- |
| Division by zero | `ZeroDivisionError` | `std::domain_error` | `nan` / `inf` parts |
| `0 ** negative` or `0 ** complex` | `ZeroDivisionError` | `std::domain_error` | `0j` (`nan` parts for `pow(0, -n)`) |
| Negative integer power of an integer `Complex` | — | `std::domain_error` | Unspecified value |
| Bad text in `cd("...")` | `ValueError` | `std::invalid_argument` | same |
| Bad text in `cin >> z` | — | Sets `failbit`. | same |

## Performance

Speed is preferred over bit-for-bit agreement with CPython; results may
differ from Python in the last bits.

- `*` is the plain four-multiplication formula. `std::complex` instead
  calls `__muldc3` to recover from NaN, which `Complex` never does.
- `a / b` multiplies by `conj(b)` and one reciprocal of `norm(b)`. Only when
  `norm(b)` under- or overflows (|b| near `1e±154` for `double`) does it
  fall back to Smith's scaling, the method of CPython's `_Py_c_quot`.
  Error stays within about 3 ulp of `|a / b|`.
- `z / x` with a scalar multiplies by `1 / x`.
- `abs` uses `sqrt(norm(z))` unless the squares under- or overflow, where it
  switches to `hypot`.
- `cout << z` and `str(z)` use `std::to_chars` (GCC 11+) for `float` and
  `double`; otherwise they search for the shortest digits from
  `digits10` upwards, at most three `printf` calls for `double`.
- `cin >> z` parses with `strtod` / `strtof` / `strtold` matching `T`,
  without copying substrings.
- Every operation takes `Complex` by value: two scalars pass in registers.

## Text format

Output matches Python's `repr(complex)`: shortest round-trip digits, no
trailing `.0`, an exponent when the decimal point is below `1e-4` or at or
above `1e16`, and a bare `2j` when the real part is `+0`.

```text
(3+4j)  2j  (1-1j)  (7+0j)  (-0+1j)  (1e+16+1e-05j)  (inf+nanj)
```

Input (`cin >> z` and `cd("...")`) accepts Python's `complex()` grammar:
`5`, `-2j`, `1+2j`, `1-j`, `j`, `1e3-2.5e-2J`, `inf+nanj`, optionally in
parentheses. `cin >> z` reads one whitespace-separated token, so `1 + 2j`
with spaces is three tokens; Python also rejects it. Underscores between
digits are not accepted.
