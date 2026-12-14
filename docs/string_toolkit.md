# String Toolkit

## Include

Include `<bits/stdc++.h>` before the library. The extensionless header
`<string_toolkit>` includes `string_toolkit.hpp`. Everything is in
`zzlib`. Functions accept a `std::string` or a `std::vector` of
comparable values (rolling hashes need integer values).

```cpp
#include <bits/stdc++.h>
#include <string_toolkit>

int main() {
    std::string s = "abracadabra";
    auto where = zzlib::find_all(s, "abra");  // {0, 7}
    auto sa = zzlib::suffix_array(s);
    auto lcp = zzlib::lcp_array(s, sa);

    zzlib::rolling_hash h(s);
    bool same = h.same(0, 3, 7, 10);  // "abra" == "abra"

    zzlib::palindromes pal(s);
    auto [start, length] = pal.longest();
}
```

Ranges are zero-based and closed, `[l, r]`, as elsewhere in the library.

## Matching

| Function | Description | Complexity |
| --- | --- | --- |
| `prefix_function(s)` | `pi[i]`: longest proper prefix of `s[0..i]` that is also its suffix. | `O(n)` |
| `z_function(s)` | `z[i]`: longest common prefix of `s` and `s[i..]`; `z[0] = n`. | `O(n)` |
| `find_all(text, pattern)` | Start of every occurrence, overlaps included (KMP). | `O(n + m)` |
| `smallest_period(s)` | Smallest `p` with `s[i] == s[i + p]` everywhere. | `O(n)` |

## Rolling hash

`rolling_hash` hashes modulo `2^61 - 1` with a base chosen at random once per
run, so anti-hash tests do not work against it. Hashes from different
instances, and from the static `rolling_hash::hash(t)`, are comparable.

| Method | Description | Complexity |
| --- | --- | --- |
| `rolling_hash(s)` / `init(s)` | Build prefix hashes. | `O(n)` |
| `get(l, r)` | Hash of `s[l..r]`; `0` for the empty range `l = r + 1`. | `O(1)` |
| `same(l1, r1, l2, r2)` | Whether the two substrings are equal (by hash). | `O(1)` |
| `lcp(i, j)` | Longest common prefix of the suffixes at `i` and `j`. | `O(log n)` |
| `rolling_hash::hash(t)` | Hash of a whole sequence, equal to `get` over the same text. | `O(|t|)` |
| `rolling_hash::concat(a, b, len_b)` | Hash of the concatenation of two hashed pieces. | `O(1)` |

## Suffix array

| Function | Description | Complexity |
| --- | --- | --- |
| `suffix_array(s)` | `sa[k]` = start of the `k`-th smallest suffix (SA-IS). | `O(n)` for strings, `O(n log n)` for vectors (coordinate compression) |
| `lcp_array(s, sa)` | `lcp[k]` = LCP of suffixes `sa[k]` and `sa[k + 1]`; length `n - 1` (Kasai). | `O(n)` |
| `count_distinct_substrings(s)` | Number of distinct non-empty substrings. | `O(n)` |

## Palindromes

`palindromes pal(s)` runs Manacher's algorithm once.

| Method | Description | Complexity |
| --- | --- | --- |
| `is_palindrome(l, r)` | Whether `s[l..r]` is a palindrome. | `O(1)` |
| `odd_at(i)` | Length of the longest palindrome centered at character `i`. | `O(1)` |
| `even_at(i)` | Length of the longest palindrome centered between `i` and `i + 1`. | `O(1)` |
| `longest()` | `{start, length}` of the leftmost longest palindromic substring. | `O(n)` |
| `radii()` | All `2n - 1` center lengths: even index `2i` is `odd_at(i)`, odd index `2i + 1` is `even_at(i)`. | `O(1)` |
