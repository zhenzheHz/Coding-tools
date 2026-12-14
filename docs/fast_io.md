# Fast I/O

## Include and setup

Include the standard headers first, then `<fast>`. The header uses C and C++ library facilities but does not include them itself. It requires C++17 for inline global objects.

```cpp
#include <bits/stdc++.h>
#include <fast>

int main() {
    int n;
    if (!(cin >> n)) return 0;
    cout << n << '\n';
}
```

Including `<fast>` defines global `cin` and `cout` macros that refer to `fast_io::in` and `fast_io::out`. They replace the standard stream names in subsequent code, so include `<fast>` after other headers and do not use `std::cin` or `std::cout` afterward.

## Input

The input object reads whitespace-separated values from `stdin`. It has a 64 KiB buffer and supports signed and unsigned integral types, `bool`, character types, `std::string`, `__int128_t`, `__uint128_t`, `float`, `double`, and `long double`. Signed integer input accepts an optional `+` or `-`; unsigned input is for non-negative values. Integer input is not range-checked, so each value must fit its destination type. Floating-point values are read as one token and parsed with `strtold`, so forms such as `1e-5` work.

| Operation | Description |
| --- | --- |
| `cin >> value` | Read a supported scalar or string. |
| `cin >> vector` / `cin >> pair` | Read elements recursively when `<slow>` is included after `<fast>`. |
| `getline(cin, line)` | Read the rest of the current line without its `\n` (a trailing `\r` is dropped too). Returns `cin`, so `while (getline(cin, line))` works. |
| `if (cin)` | Check whether the most recent extraction succeeded. |

As with `std::cin`, `cin >> value` leaves the character after the token unread, so after `cin >> n` a `getline` first returns the (usually empty) rest of that line.

`char`, `signed char`, and `unsigned char` read one non-whitespace character. For a byte interpreted as a number, read an integer type instead.

## Output

The output object buffers writes in 64 KiB and flushes when full or when the program exits. It supports integral types, 128-bit integers, booleans, character types, C strings, `std::string`, and floating-point values. Floating-point values are written like `std::cout` does: 6 significant digits by default, changed with `setprecision` and `fixed`. Newlines and spaces must be written explicitly (or use `endl`).

| Operation | Description |
| --- | --- |
| `cout << value` | Write a supported scalar or string. |
| `cout << vector` / `cout << pair` | Write elements when `<slow>` is included after `<fast>`. |
| `cout << setprecision(k)` / `cout.precision(k)` | Use `k` digits for later floating-point values (significant digits, or digits after the point with `fixed`). |
| `cout << fixed` / `cout << defaultfloat` | Switch to fixed-point / back to the default format. |
| `cout << endl` / `cout << flush` | Write `\n` and flush / just flush. |
| `cout.flush()` | Flush buffered output immediately. |

`cin.tie(nullptr)`, `cout.tie(nullptr)` and `ios_base::sync_with_stdio(0)` compile as before, so the default template works with `<fast>` unchanged.

## Complete example with `<slow>`

`<slow>` supplies vector and pair stream operators for both standard streams and `fast_io` streams.

```cpp
#include <bits/stdc++.h>
#include <fast>
#include <slow>

int main() {
    int n;
    if (!(cin >> n)) return 0;

    std::vector<long long> values(n);
    cin >> values;

    long long sum = 0;
    for (long long value : values) sum += value;
    cout << sum << '\n';
}
```
