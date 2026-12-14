# Shared Core (`library/core/`)

Internal helpers that the library headers share. Solutions do not include them
directly; every header pulls in the ones it needs, and `ccb` expands them like
any other include.

| Header | Contents | Used by |
| --- | --- | --- |
| `core/config.hpp` | The one debug switch: `LOCAL` turns on `ZZ_LIBRARY_DEBUG`. Every runtime check in the library is written as `#ifdef ZZ_LIBRARY_DEBUG`. | `complex_number`, `fenwick`, `heap`, `matrix`, `modint`, `sparse_table`, `treap`, `dsu/`, `seg_tree/` |
| `core/random.hpp` | `detail::splitmix64`, `detail::random_seed()` (clock, `random_device` and a counter) and `detail::splitmix_rng`, an 8-byte generator. | `hash_map`, `ordered_set`, `treap`, `core/hash.hpp` |
| `core/hash.hpp` | `detail::hash_combine(h, x)`, the order-sensitive way to fold one more field into a hash. | `hash_map`, `Complex` and modint `std::hash` |
| `core/traits.hpp` | `detail::is_integer_v` (`std::is_integral_v` plus `__int128`, which `-std=c++17` leaves out), `is_signed_integer_v`, `is_int128_v`, `is_complex_v`, `real_type_t` and `is_floating_like_v` (floating point or `Complex` of it). | `hash_map`, `matrix`, `modint` |

What this sharing gives across headers:

- Defining `ZZ_LIBRARY_DEBUG` alone (without `LOCAL`) now turns on the checks
  of every header, including `disjoint_set`, `heap` and `treap`.
- `hash_map` takes `__int128` keys under `-std=c++17` and modint keys; modint
  also works in `std::unordered_map` / `std::unordered_set`.
- `matrix<Complex<double>>` eliminates with pivoting by `abs` and `eps`, like
  `matrix<double>`, instead of the exact-field path.
- `debug(x)` prints the library's data structures; see
  [Debugging Utilities](debugging.md#zzlib-types).

`graph.hpp`, `number_theory.hpp` and `string_toolkit.hpp` keep their own
copies of these helpers for now.
