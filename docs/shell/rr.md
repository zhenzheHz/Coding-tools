# `rr` Command

## Purpose

`rr` compiles and runs a C++ or C source file, or runs a Python script. It can
use the source remembered by `mkcpp` or `mkpy`.

## Usage and arguments

```sh
rr [-ck] [-san] [file]
```

With no argument, `rr` uses the source path stored in `.cp-tools-current`. A
file path selects another source. Supported extensions are `.cpp`, `.c`, and
`.py`; if no recognized extension is present, `.cpp` is appended. Only one
source path can be passed, and the source file must exist.

`-ck` enables bounds checking for C++ sources only. `-san` enables
AddressSanitizer and UndefinedBehaviorSanitizer for C and C++ sources. Options
can be combined in any order but must come before the file name.

## Build and run behavior

| Source | Behavior |
| --- | --- |
| `.cpp` | Compile as C++17 with `-O2 -Wall -Wextra -DLOCAL` and the project library include path, then run the executable. When the terminal supports color, `-DDEBUG_COLOR=1` is added so `debug.hpp` output is colored even though `stderr` is captured. |
| `.c` | Compile as C17 with `-O2 -Wall -Wextra`, then run the executable. |
| `.py` | Run with `${PYTHON:-python3}`. |

The command displays program stdout and stderr, elapsed time, and exit code.
Its exit code matches the program's exit code. A missing source, unsupported
extension, compiler failure, or missing Python interpreter returns a nonzero
status. Compilation failures are reported as `Compilation error`.

## Bounds checking

`rr -ck` adds `-D_GLIBCXX_DEBUG`, which turns on the libstdc++ debug mode.
Every `operator[]` on `vector`, `string`, `deque`, and `array` is then checked,
just like `at()`, without changing the source. Iterator misuse, such as using
invalidated iterators or calling `lower_bound` on an unsorted range, is caught
as well.

An out-of-range access does not throw `std::out_of_range`. Instead, the program
prints the bad index and the container size to `stderr` and aborts, so `rr`
reports `Runtime Error` with exit code `134`:

```text
Error: attempt to subscript container with out-of-bounds index 5, but
container only holds 3 elements.
```

Debug mode adds checks that can be linear time, so programs may run much
slower. Built-in arrays such as `int a[N]` are not checked. Use `-ck` only to
locate a crash locally; it does not affect the code produced by `ccb`.

## Sanitizers

`rr -san` adds `-g -fsanitize=address,undefined -fno-omit-frame-pointer`. Out-of-bounds
access on heap, stack and built-in arrays, use after free, signed integer
overflow and similar mistakes are reported on `stderr` with the source line,
for example `heap-buffer-overflow ... oob.cpp:2 in main`. The program runs
several times slower. Sanitizers need compiler support; MinGW on Windows does
not provide AddressSanitizer.

## Precompiled header

C++ compiles use a precompiled `<bits/stdc++.h>` for the same flags when one
is ready, and otherwise build one in the background for next time. This does
not change the result, only the compile time. See [`pch`](pch.md).

## Input redirection

Standard input is passed to the program, so shell input redirection works for
all supported source types:

```sh
rr A.cpp < A_test01.in
rr A.c < A_test01.in
rr A.py < A_test01.in
```

## Environment

| Variable | Purpose |
| --- | --- |
| `CXX` | Select the C++ compiler. |
| `CC` | Select the C compiler. |
| `CP_INCLUDE` / `CP_LIBRARY` | Override the library include path. |
| `PYTHON` | Select the Python interpreter. |
| `CP_NO_PCH` | Disable the precompiled `<bits/stdc++.h>` (see [`pch`](pch.md)). |

## Examples

```sh
rr                 # Run the remembered source.
rr A               # Run A.cpp.
rr A.cpp           # Run a C++ source directly.
rr -ck A.cpp       # Run with STL bounds checking.
rr sample.c        # Compile and run C.
rr solution.py     # Run Python.
```
