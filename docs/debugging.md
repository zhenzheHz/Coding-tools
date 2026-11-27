# Debugging Utilities

## Include and enable

Include `<bits/stdc++.h>` first, then `<debug.hpp>`. The macros are active only when `LOCAL` is defined. Without `LOCAL`, debug and tracing macros do not print; `trace_return(value)` still behaves as `return value`.

```cpp
#include <bits/stdc++.h>
#include <debug.hpp>

int main() {
    int answer = 42;
    debug(answer);
}
```

`<slow>` includes `<debug.hpp>` automatically. `rr` compiles with `-DLOCAL`; `ccb` preprocesses without `LOCAL`, so debug output is removed while program control flow remains intact. All debug output goes to `stderr`.

## Variables and checks

| Macro | Description |
| --- | --- |
| `debug(a, b, ...)` | Print expression names and values. |
| `debug_if(condition, a, b, ...)` | Print values only when the condition is true. |
| `debug_limit(k, a, b, ...)` | Print at most `k` times per source line, then report once that output was suppressed. |
| `debug_once(a, b, ...)` | Print once per source line. |
| `ensure(condition, a, b, ...)` | If false, print the condition, location, and values, then abort. |

Supported values include arithmetic types, strings, pointers, pairs, tuples, bitsets, optionals, variants, standard containers, and 128-bit integers. Types with `operator<<` are also supported. Register other structs with `DEBUG_STRUCT` at global scope after defining the type and before printing it; up to 16 fields can be listed.

```cpp
struct Point { int x, y; };
DEBUG_STRUCT(Point, x, y)

int main() {
    Point p{2, 5};
    debug(p);
}
```

## 2D and 3D grids

`debug2` and `debug3` print aligned cells with row and column indices. Vectors, arrays, and deques provide their own dimensions; C arrays need explicit dimensions.

```cpp
debug2(grid);                 // Infer dimensions.
debug2(grid, rows, columns);  // Print indices [0, rows) x [0, columns).
debug2(grid, r1, r2, c1, c2); // Print closed ranges [r1, r2] x [c1, c2].

debug3(cube);
debug3(cube, x, y, z); // Print dimensions [0, x) x [0, y) x [0, z).
```

For grid cells, `char` values are unquoted and `bool` values are printed as `1` or `0`.

## Recursion tracing

Put `TRACE(args...)` at the start of a function. It prints the function name and arguments, tracks nesting depth, and prints a closing brace when the function scope exits. Use `trace_return(value)` for traced returns; it logs the returned value and returns it. In a `void` function, use `trace_return()`.

```cpp
int fib(int n) {
    TRACE(n);
    if (n < 2) trace_return(n);
    trace_return(fib(n - 1) + fib(n - 2));
}
```

`TRACE_DEPTH()` returns the current recursion depth. Without `LOCAL`, `TRACE(...)` is removed, `TRACE_DEPTH()` is `0`, and `trace_return(value)` becomes `return value`.

## Timing and memory

| Macro | Description |
| --- | --- |
| `TIMER("label")` | Print elapsed time when the current scope exits. The label is optional. |
| `TIC()` | Save a timestamp. |
| `TOC("label")` | Print elapsed time since the last `TIC()`; before any `TIC()`, measure from program startup. |
| `MEM_USAGE("label")` | On Linux, print current RSS, peak RSS, and peak virtual memory. Other platforms report that the measurement is unavailable. |

```cpp
TIC();
run_algorithm();
TOC("algorithm");

{
    TIMER("scope");
    run_part();
}
MEM_USAGE("after run");
```
