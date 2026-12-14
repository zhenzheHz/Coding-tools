# `mkpy` Command

## Purpose

`mkpy` creates a Python source file with an author/date comment and records it
as the current source for commands such as `rr`.

## Usage and arguments

```sh
mkpy [-io] <filename[.py]>
```

The `.py` suffix is optional. Existing files are never overwritten. Without
`-io`, the command creates a file containing only the author/date header and
opens it in an editor. With `-io`, it copies `library/default_code_py.py` after
the header and does not open an editor.

## Behavior

The file starts with the header produced by `codeheader '#'`. Its path is saved
in `.cp-tools-current` in the current working directory. For `-io`, the Python
template path can be set with `CP_PY_TEMPLATE`, or selected from `CP_LIBRARY`
when `CP_PY_TEMPLATE` is unset. Without `-io`, the command opens the file using
`CODE_EDITOR`, then `EDITOR`, then `code`. The default template binds
`input = sys.stdin.readline` and `write = sys.stdout.write` for fast I/O, and
leaves `print` unchanged.

```sh
mkpy answer
mkpy -io script.py
```

## Environment

| Variable | Purpose |
| --- | --- |
| `CP_AUTHOR` | Set the author name in the generated header. |
| `CP_PY_TEMPLATE` | Select a custom Python source template for `-io`. |
| `CP_LIBRARY` | Select the template directory when `CP_PY_TEMPLATE` is unset. |
| `CODE_EDITOR` / `EDITOR` | Select the editor, in that order; `code` is the fallback. |
