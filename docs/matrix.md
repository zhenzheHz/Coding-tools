# Matrices

## Include and construct

Include `<bits/stdc++.h>` before the library. The extensionless header
`<matrix>` includes `matrix.hpp`. Everything is in `zzlib`. Indices are
zero-based.

```cpp
#include <bits/stdc++.h>
#include <modint>
#include <matrix>

using namespace zzlib;
using mint = mint998;

int main() {
    matrix<mint> f{{1, 1}, {1, 0}};
    mint fib = f.pow(1000000000000000000LL)[0][1];  // Fibonacci number

    matrix<long long> a(3, 3);       // 3 x 3 zero matrix
    a[0][1] = 5;
    long long d = a.det();           // Exact for integers (Bareiss)

    matrix<double> m{{2, 1}, {1, 3}};
    if (auto s = m.solve({3, 5})) {  // Solve m x = b
        double x0 = s->x[0];         // 0.8
    }

    min_plus_matrix<long long> w(4, 4);  // Every entry starts as "no edge"
    w[0][1] = 7;
    long long len = w.pow(3)[0][2];      // Shortest walk of exactly 3 edges
}
```

Define `LOCAL` or `ZZ_LIBRARY_DEBUG` to check indices (`std::out_of_range`)
and shapes (`std::invalid_argument`).

## Types

| Type | Description |
| --- | --- |
| `matrix<T>` | Dense row-major matrix over `T` with ordinary `+` and `*`. `T` may be an integer, a floating-point type, a modint or any type with the arithmetic operators. |
| `matrix<T, Semiring>` | Same storage with a custom `+` and `*`; see [Semirings](#semirings). |
| `min_plus_matrix<T>` | `matrix<T, min_plus_semiring<T>>`: `+` is `min`, `*` is `+`. |
| `max_plus_matrix<T>` | `matrix<T, max_plus_semiring<T>>`: `+` is `max`, `*` is `+`. |

## Construction and access

| Method | Description | Complexity |
| --- | --- | --- |
| `matrix<T> a(n, m)` | `n x m` matrix filled with the semiring's zero (`0` by default). | `O(nm)` |
| `matrix<T> a(n, m, v)` | Every entry is `v`. | `O(nm)` |
| `matrix<T> a{{1, 2}, {3, 4}}` | From nested braces; rows must have equal length. | `O(nm)` |
| `matrix<T> a(vec2d)` | From `std::vector<std::vector<T>>`. | `O(nm)` |
| `matrix<T>::identity(n)` | Identity matrix. | `O(n^2)` |
| `a[i][j]` | Read or write an entry. | `O(1)` |
| `a.rows()` / `a.cols()` | Size. `a.size()` is `a.rows()`. | `O(1)` |
| `for (auto row : a)` | Iterate over the rows; each row supports `[j]`, `size()` and range-for. | |

## Arithmetic

| Method | Description | Complexity |
| --- | --- | --- |
| `a + b`, `a += b` | Entry-wise semiring `+`. | `O(nm)` |
| `a - b`, `a -= b`, `-a` | Entry-wise subtraction (default semiring only). | `O(nm)` |
| `a * b`, `a *= b` | Matrix product, `i-k-j` loop order, zero entries of `a` skipped. | `O(nmk)` |
| `a * c`, `c * a`, `a *= c` | Multiply every entry by the scalar `c`. | `O(nm)` |
| `a * v` | Product with a `std::vector<T>` of size `cols()`. | `O(nm)` |
| `a.pow(e)` | `a^e` for a square `a` and `e >= 0`; `a.pow(0)` is the identity. | `O(n^3 log e)` |
| `a.transpose()` | Transpose. | `O(nm)` |
| `a == b`, `a != b` | Same shape and entries. | `O(nm)` |

## Linear algebra

These need the default semiring. `det` also works for integer `T`; the others
need division, so use `double`, a modint or a fraction type. Using them with
an integer `T` is a compile error.

| Method | Description | Complexity |
| --- | --- | --- |
| `a.det()` | Determinant. Integers use fraction-free Bareiss elimination with `__int128` intermediates, exact whenever the answer fits in `T`. | `O(n^3)` |
| `a.rank()` | Rank. | `O(nm min(n, m))` |
| `a.inverse()` | `std::optional<matrix>`; `std::nullopt` when `a` is singular. | `O(n^3)` |
| `a.solve(b)` | Solves `a x = b`. Returns `std::optional<solution>`; `std::nullopt` when there is no solution. | `O(nm min(n, m))` |
| `a.gauss()` | Turns `a` itself into reduced row echelon form and returns the rank. | `O(nm min(n, m))` |
| `det_mod(a, m)` | Determinant of a `matrix<long long>` modulo any `m >= 1`, prime or not, by Euclidean row reduction. | `O(n^2 (n + log m))` |

`solution` has two members:

| Member | Description |
| --- | --- |
| `x` | One solution, with every free variable set to `0`. |
| `basis` | A basis of the null space of `a`. Every solution is `x` plus a combination of these vectors, so the solution set has dimension `basis.size() = cols() - rank()`. |

For floating-point `T`, and for `zzlib::Complex` of a floating-point type,
elimination picks the pivot with the largest absolute value and treats
`|x| <= matrix<T>::eps` as zero. The default `eps` is `1e-9`;
change it with `matrix<double>::eps = 1e-12;` (`eps` of `matrix<cd>` is a
`double`). For exact types such as modint,
the first non-zero entry is the pivot.

## Semirings

A semiring is a struct with four static functions:

```cpp
struct my_semiring {
    static T zero();                      // identity of add, and x * zero = zero
    static T one();                       // identity of mul
    static T add(const T& a, const T& b);
    static T mul(const T& a, const T& b);
};
```

`matrix<T, my_semiring>` then uses them for construction, `+`, `*`, scalar
multiplication, `identity` and `pow`. Subtraction and linear algebra are
only available with the default `plus_times_semiring<T>`.

| Semiring | `zero()` | `one()` | `add` | `mul` | Use |
| --- | --- | --- | --- | --- | --- |
| `plus_times_semiring<T>` (default) | `0` | `1` | `+` | `*` | Ordinary matrices, counting walks. |
| `min_plus_semiring<T>` | `inf()` = `numeric_limits<T>::max()` | `0` | `min` | `+` | Shortest walk with exactly `k` edges. |
| `max_plus_semiring<T>` | `neg_inf()` = `numeric_limits<T>::lowest()` | `0` | `max` | `+` | Longest walk with exactly `k` edges. |

In the min-plus and max-plus semirings, `inf()` / `neg_inf()` mean "no path"
and stay so through `*`. A sum of finite entries is not checked for overflow,
so keep path lengths well below the limit of `T`.

## Text format

| Use | Format |
| --- | --- |
| `std::cout << a` | One row per line, values separated by spaces, no trailing newline. |
| `std::cin >> a` | Reads `rows() * cols()` values into a matrix that already has its size. |
| `debug(a)` | `a = {{1,2,3},{4,5,6}}`. |
| `debug2(a)` | Grid with row and column indices. |
