# `pch` Command

## Purpose

`pch` keeps a precompiled `<bits/stdc++.h>` so `rr` and `sb` compile C++
faster. Parsing `<bits/stdc++.h>` is most of the compile time of a typical
solution: with the precompiled header, compiling a short program takes about
0.2 s instead of 0.7 s.

## Automatic use

Nothing needs to be run by hand. Each time `rr` or `sb` compiles a `.cpp` file,
it asks `pch` for a header built with exactly the same compiler and flags:

- If one is ready, its directory is added with `-I`, and GCC uses
  `bits/stdc++.h.gch` from there instead of parsing the header.
- If not, the compile goes ahead normally while `pch` builds the header in the
  background (a few seconds). Later compiles use it.

GCC only uses a precompiled header whose flags match; otherwise it silently
falls back to the normal header, so the result of a compile never changes.
`-ck` and `-san` need their own headers, which are built the first time each is
used. `-DDEBUG_COLOR=...` and include paths do not affect the header, so `rr`
in and out of a terminal shares one. Upgrading the compiler starts a new one.

If the compiler cannot precompile the header (for example, Clang's
`<bits/stdc++.h>` is missing), `pch` remembers that and stops trying.

## Usage

```sh
pch build [-ck] [-san]   # Build the header for rr's flags now, in the foreground.
pch status               # List cached headers with their size and flags.
pch clean                # Delete every cached header.
```

`pch build` is optional; it only saves the one slow compile before the header
exists. Each header is about 130–160 MB, so four variants (plain, `-ck`,
`-san`, `-ck -san`) take about 600 MB. Use `pch clean` to reclaim the space;
headers are rebuilt when needed.

## Environment

| Variable | Purpose |
| --- | --- |
| `CP_NO_PCH` | Set to any value to disable precompiled headers in `rr` and `sb`. |
| `CP_PCH_DIR` | Cache directory. Default: `${XDG_CACHE_HOME:-~/.cache}/coding-tools/pch`. |
| `CXX` | Compiler used by `pch build`. |
