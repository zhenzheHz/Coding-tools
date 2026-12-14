# Hash Map

## Include and construct

Include `<bits/stdc++.h>` before the library. The extensionless header
`<hash_map>` includes `hash_map.hpp`.

```cpp
#include <bits/stdc++.h>
#include <hash_map>

int main() {
    zzlib::hash_map<std::string, int> frequency;
    ++frequency["apple"];
    frequency.try_emplace("pear", 2);
    if (frequency.contains("apple")) {
        int count = frequency.at("apple");
    }
}
```

## Template parameters and namespace

The public type is `zzlib::hash_map<K, V, Hash, KeyEqual>`. `K` and `V`
are the key and mapped types; `Hash` and `KeyEqual` default to the library's
hash and `std::equal_to<K>`. The type and supported hash helpers live in the
`zzlib` namespace.

## Shared behavior

The map is an open-addressing table in the style of SwissTable: one control
byte per slot holds 7 hash bits, and lookups compare eight control bytes at a
time before touching any key. The maximum load factor is `7/8`. A default map
allocates nothing until its first insertion. Lookup, insertion, and erasure
take expected `O(1)` time and worst-case `O(n)` time. Iteration order is
unspecified.

Anti-hash tests: every container draws its own random seed at runtime (from
`random_device`, the clock, and an address), and every default hash mixes that
seed in. Test data written in advance cannot know the seed, so it cannot force
collisions. This holds for integers, strings, and composite keys. Strings never
use `std::hash`, which has known seed-independent collisions. A custom `Hash`
is mixed with the seed afterwards, but keys that the custom hash itself maps to
the same value will still collide.

The default hash supports integral keys (including `__int128` / `zzlib::i128`
under `-std=c++17`), enum keys, every type with a `std::hash` (so modint and
`Complex` keys work), `std::string`, `std::string_view`, and recursively
hashable `std::pair`, `std::vector`, `std::array`, `std::tuple`, ordered sets,
and unordered sets. For other key types, provide a `Hash` callable. It is
called as `hash(key)`; `KeyEqual` is called as
`equal(stored_key, key)`. Equal keys must produce equal hashes. Key and mapped
value types must be nothrow move-constructible.

## Methods

| Method | Description | Complexity |
| --- | --- | --- |
| `hash_map()` / `hash_map(hash, equal)` | Create an empty map with default or supplied hash and equality objects. | `O(1)` |
| `operator[](key)` | Return the mapped value, inserting a value-initialized one when absent. | Expected `O(1)` |
| `at(key)` | Return the mapped value; throw `std::out_of_range` if absent. | Expected `O(1)` |
| `find(key)` | Return an iterator to the entry or `end()`. | Expected `O(1)` |
| `contains(key)` / `count(key)` | Test whether a key exists; `count` returns zero or one. | Expected `O(1)` |
| `try_emplace(key, args...)` | Construct the mapped value only when absent; return `{iterator, inserted}`. | Expected `O(1)` |
| `insert(pair)` | Insert a key/value pair; return `{iterator, inserted}`. | Expected `O(1)` |
| `erase(key)` | Erase the key; return one if it existed, otherwise zero. | Expected `O(1)` |
| `erase(iterator)` | Erase the entry and return an iterator to the following slot. | Expected `O(1)` |
| `clear()` | Remove all entries while retaining the allocated table. | `O(capacity)` |
| `reserve(n)` | Reserve capacity for at least `n` entries. | `O(n)` expected |
| `begin()` / `end()` | Iterate over stored key/value pairs; iteration order is unspecified. | `begin()` may scan up to `O(capacity)` slots. |
| `size()` / `empty()` | Return the number of entries / whether the map is empty. | `O(1)` |
| `verify()` | Check table invariants; intended for debugging and validation. | Expected `O(capacity)` |

Iterators follow table slots and can be invalidated by insertion, erasure, or
rehashing. Do not retain iterators across modifications.
