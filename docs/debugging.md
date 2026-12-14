# Debugging Utilities

## Include and enable

Include `<bits/stdc++.h>` first, then `<debug.hpp>`. The macros are active only when `LOCAL` is defined. Without `LOCAL`, debug and tracing macros do not print; `TRACE_RET(value)` still behaves as `return value`.

```cpp
#include <bits/stdc++.h>
#include <debug.hpp>

int main() {
    int answer = 42;
    debug(answer);
}
```

With GCC, the printing helpers are compiled with `-O0` even when the program uses `-O2`, which roughly halves the extra compile time that `debug(...)` calls add. Only the debug code is affected; the solution itself is still optimized.

`<slow>` includes `<debug.hpp>` automatically. `rr` compiles with `-DLOCAL`; `ccb` preprocesses without `LOCAL`, so debug output is removed while program control flow remains intact. All debug output goes to `stderr`.

## Variables

| Macro | Description |
| --- | --- |
| `debug(a, b, ...)` | Print expression names and values. |
| `debug_limit(k, a, b, ...)` | Print at most `k` times for this source line, then say once that further output is hidden. Useful inside loops. |
| `debug_if(cond, a, b, ...)` | Print only when `cond` is true. |
| `debug_range(a, l, r)` | Print the closed range `a[l..r]` of a container, C array, or pointer. |
| `debug_arr(a, n)` | Same as `debug_range(a, 0, n - 1)`: the used part of a global array such as `int a[N]`. |
| `debug_bin(x)` / `debug_bin(x, width)` | Print an integer in binary, most significant bit first, followed by its decimal value. |

```text
[L5 main] a[2..5] = {4,1,5,9}
[L6 main] mask = 0b00000101 (5)
```

`debug_range` skips the part of the range outside a known size and says what it printed, for example `(size 8, printed [0..7])`. Pointers have no known size, so the range is trusted. `debug_bin` without a width drops leading zeros; a negative value shows every bit of its type.

Each line starts with `[L<line> <function>]`, colored when `stderr` is a terminal. `rr` captures `stderr` in a file, so it passes `-DDEBUG_COLOR=1` itself when its own output is a terminal. Set `NO_COLOR=1`, or compile with `-DDEBUG_COLOR=0` / `-DDEBUG_COLOR=1`, to override.

Containers with more than 50 items are shortened to their first 20 and last 10 items, so printing a large array does not flood the output:

```text
[L8 main] v = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,...70 more...,90,91,92,93,94,95,96,97,98,99}
```

Each nesting level is shortened separately. To change the limit, define `DEBUG_MAX_ELEMS` before including the header (`0` never shortens), or print a sub-range with `debug(vector(v.begin() + l, v.begin() + r))`.

Supported values include arithmetic types, strings, pointers, pairs, tuples, bitsets, optionals, variants, standard containers, and 128-bit integers. Types with `operator<<` are also supported. Register other structs with `DEBUG_STRUCT` at global scope after defining the type and before printing it; up to 16 fields can be listed.

### zzlib types

`debug.hpp` handles only standard types. Printers for the library's own data
structures live in `debug_zzlib.hpp`, which `debug.hpp` includes by itself
under `LOCAL`; nothing extra is needed, and headers can be included in any
order. Long sequences are shortened the same way as standard containers.

| Type | Printed as |
| --- | --- |
| `Complex`, modint, `i128` / `u128` | Their usual text (`(3+4j)`, `7`, `1267650600228229401496703205376`). |
| `ordered_set`, `treap`, `hash_map`, `matrix` | Like standard containers. |
| `fenwick_tree`, `monoid_tree`, `sparse_table`, `Segment_tree` (`zkw`, `lazy`, `persistent`, `beats`) | The current values `{a[0],a[1],...}`. A `lazy` tree spans its whole domain `[0, 1e9]`. |
| Other `Segment_tree` kinds, `trie`, `monotonic_stack` | `{size: n}`. |
| `heap` | Items in pop order; heaps that cannot be copied (`leftist`, `binomial`, `pairing`, `fibonacci`) show `{top: x, size: n}`. |
| `disjoint_set` | `basic`: every group, such as `{{0,3},{1},{2,4}}`; other kinds: `{components: k}`. |
| `binary_trie`, `veb_tree` | Stored values in ascending order. |

To teach `debug` another type, specialize `debug_detail::Printer<T>` with
`static constexpr bool enabled = true;` and a static
`print(debug_detail::Context&, const T&)`, as `debug_zzlib.hpp` does.

```cpp
struct Point { int x, y; };
DEBUG_STRUCT(Point, x, y)

int main() {
    Point p{2, 5};
    debug(p);
}
```

## 2D and 3D grids

`debug2` and `debug3` print aligned cells with row and column indices. Without explicit dimensions, the size is inferred from the container; rows may have different lengths (such as adjacency lists), and missing cells are left blank.

```cpp
debug2(grid);                 // Infer dimensions.
debug2(grid, rows, columns);  // Print indices [0, rows) x [0, columns).
debug2(grid, r1, r2, c1, c2); // Print closed ranges [r1, r2] x [c1, c2].

debug3(cube);
debug3(cube, x, y, z); // Print dimensions [0, x) x [0, y) x [0, z).
```

For grid cells, `char` values are unquoted and `bool` values are printed as `1` or `0`.

## Recursion tracing

Put `TRACE(args...)` on the first line of a function, and write `TRACE_RET(value)` instead of `return value;` to show the returned value. In a `void` function, use `TRACE_RET()` or simply let the function end.

```cpp
int fib(int n) {
    TRACE(n);
    if (n < 2) TRACE_RET(n);
    TRACE_RET(fib(n - 1) + fib(n - 2));
}
```

Calling `fib(3)` prints:

```text
┌ fib(n = 3)
│ ┌ fib(n = 2)
│ │ fib(n = 1) → 1
│ │ fib(n = 0) → 0
│ └ fib(n = 2) → 1
│ fib(n = 1) → 1
└ fib(n = 3) → 2
```

- A call that makes no nested calls is shown on one line: `fib(n = 1) → 1`.
- A call with nested calls opens with `┌` and closes with `└`; the closing line repeats the call and shows its result, so you can match them even when far apart.
- `debug(...)` inside a traced function is indented to the same level.

`TRACE_DEPTH()` returns the current recursion depth. Using `TRACE_RET` without `TRACE` fails to compile with an error naming `TRACE_RET_requires_TRACE_at_function_start`. Without `LOCAL`, `TRACE(...)` is removed, `TRACE_DEPTH()` is `0`, and `TRACE_RET(value)` becomes `return value`.

## Assertions and timing

`debug_assert(condition, values...)` does nothing while the condition holds. When it fails, it prints the condition and the listed values, then aborts (exit code `134`):

```cpp
debug_assert(i < n, i, n);
```

```text
[L12 solve] debug_assert(i < n) failed: i = 5, n = 5
```

`debug_time()` prints the time since the program started and since the previous `debug_time()`:

```text
[L30 main] time = 12.345 ms (+1.200 ms)
```

Without `LOCAL`, both expand to nothing, like `debug(...)`.
