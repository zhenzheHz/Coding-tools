# `sb` Command

## Purpose

`sb` compiles the selected C++ source, runs every matching saved input file,
and compares each result with its expected output.

## Usage and arguments

```sh
sb [-ck] [-e] [-t seconds] [file.cpp|file.py]
```

With no file argument, `sb` uses `.cp-tools-current`. A name without an
extension is treated as `.cpp`; `.py` sources run with `${PYTHON:-python3}`.
It searches for `<source>_test*.in` files and pairs each with a `.out` file of
the same name.

| Option | Effect |
| --- | --- |
| `-ck` | Compile C++ with `-D_GLIBCXX_DEBUG` (see `rr -ck`). |
| `-e` | Compare output exactly. By default, trailing spaces on each line and trailing blank lines are ignored, as most judges do. |
| `-t seconds` | Time limit per test (default `5`, or `CP_TIME_LIMIT`). Decimals such as `0.5` work. |

## Results and exit status

Each case reports `Accepted`, `Wrong Answer`, `Runtime error` (with the exit
code), `Time Limit Exceeded`, or `Compilation error`, plus its running time in
milliseconds. The time includes a few milliseconds of process start-up. A
missing `.out` file is reported as a wrong answer. `sb` exits with status zero
only when every case passes. Compiler errors are shown; the program's own
stderr is hidden. The time limit uses `perl`; without it, tests run without a
limit.

```sh
sb
sb A
sb -t 2 B.cpp
sb solve.py
```

## Environment

| Variable | Purpose |
| --- | --- |
| `CXX` | Select the C++ compiler. |
| `CP_INCLUDE` / `CP_LIBRARY` | Override the library include path. |
| `GPP_ARGS` | Add compiler flags. |
| `CP_TIME_LIMIT` | Default time limit in seconds. |
| `PYTHON` | Python interpreter for `.py` sources. |
| `CP_NO_PCH` | Disable the precompiled `<bits/stdc++.h>` (see [`pch`](pch.md)). |
