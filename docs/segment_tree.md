# Segment Trees: `magic_tree` and `seg_tree`

## Include and select a type

Include `<bits/stdc++.h>` before the library. The two umbrella headers `<magic_tree>` and `<seg_tree>` both include every segment-tree type. To keep a preprocessed submission small, include one implementation directly, for example `<seg_tree/zkw>` or `<seg_tree/beats>`.

```cpp
#include <bits/stdc++.h>
#include <seg_tree/zkw>

int main() {
    zzlib::Segment_tree<long long, zzlib::zkw> seg;
    seg.init({4, 2, 7, 2});
    seg.add(1, 3, 5);
    long long total = seg.query_sum(0, 3);
}
```

## Template parameters and namespace

The public type is `zzlib::Segment_tree<T, Type>`. `T` is the value and aggregate type (for example, `long long`); `Type` is a tag that chooses which implementation backs the tree. The second parameter is optional: `Segment_tree<T>` means `Segment_tree<T, zkw>`.

Both the class and its implementation tags live in the `zzlib` namespace. Either qualify both names, as in `zzlib::Segment_tree<long long, zzlib::lazy>`, or import the names you use with a `using` declaration. The include header must provide the selected tag; umbrella headers provide all tags, while a direct header such as `<seg_tree/zkw>` provides that implementation.

| Type tag | Implementation |
| --- | --- |
| `zkw` | Fixed-size sequence tree; the default. |
| `lazy` | Dynamic tree over `[0, 1,000,000,000]`. |
| `domain` | Dynamic tree over a configured coordinate interval. |
| `persistent` | Branchable versions of a sequence tree. |
| `wavelet` | Static order statistics, value sums, distinct counts, and mex. (`kth` is a deprecated alias.) |
| `xy_plane` | Dynamic 2D point values. |
| `beats` | Segment Tree Beats. |
| `coverage` | Coordinate-compressed interval coverage length. |

The tag is a compile-time choice, not a runtime setting. Each tag exposes its own operation set, so call only methods documented for the selected implementation.

`monoid_tree<T, op, e>` is also available as an independent iterative tree. It is not selected through a `Segment_tree` type tag. Include `<seg_tree/monoid_tree>` directly or use the `<magic_tree>` umbrella.

## Shared conventions

- Sequence indices are zero-based; sequence intervals are closed `[l, r]`.
- `where_min` and `where_max` return the leftmost index on ties.
- `domain` and `xy_plane` use configured, closed coordinate intervals.
- `lazy` covers indices `[0, 1,000,000,000]`.
- Define `LOCAL` (for example, compile with `-DLOCAL`) to enable debug checks. Without `LOCAL` or `ZZ_LIBRARY_DEBUG`, checks are compiled out.
- Select a numeric `T` that supports the required arithmetic and can hold range sums. `query_gcd` requires an integer-like type supporting `%`.

## `zkw` - fixed-size sequence

Initialize with `init(values)` or the vector constructor. Storage is contiguous; space is `O(n)`.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(const std::vector<T>& values)` | Replace the sequence. | `O(n)` |
| `set(i, x)` | Assign one element. | `O(log n)` |
| `add(i, x)` | Add to one element. | `O(log n)` |
| `add(l, r, x)` | Add `x` to every value in `[l, r]`. | `O(log n)` |
| `assign(l, r, x)` | Assign every value in `[l, r]` to `x`. | `O(log n)` |
| `query_min(l, r)` / `query_max(l, r)` | Return a range extremum. | `O(log n)` |
| `where_min(l, r)` / `where_max(l, r)` | Return the leftmost extremum index. | `O(log n)` |
| `query_sum(l, r)` | Return the range sum. | `O(log n)` |
| `query_gcd(l, r)` | Return the non-negative GCD of all values. | `O(log n)` |
| `get(i)` | Return one element. | `O(log n)` |
| `max_right(l, pred)` | Largest `r` with `pred(summary of [l, r])` true; `l - 1` if it fails at `l`. | `O(log n)` |
| `min_left(r, pred)` | Smallest `l` with `pred(summary of [l, r])` true; `r + 1` if it fails at `r`. | `O(log n)` |
| `size()` / `empty()` | Return sequence length / whether it is empty. | `O(1)` |

The predicate receives a `range_summary` with members `sum`, `minimum`, `maximum`, and `length`, and must be monotone: true for short ranges, then false once the range grows past some point. For example, the first index from `l` whose prefix sum reaches `k` is `seg.max_right(l, [&](const auto& s) { return s.sum < k; }) + 1`, and the end of the run starting at `l` with every value `<= x` is `seg.max_right(l, [&](const auto& s) { return s.maximum <= x; })`.

`query_gcd` is over the values themselves. GCD data is built lazily: the first `query_gcd` call costs `O(n)`, and until then updates do no GCD work. Empty sequences cannot be queried or updated.

## `lazy` - dynamic tree on a fixed coordinate range

The domain is `[0, 1,000,000,000]`; positions outside the initialized vector start at zero. `init(values)` maps `values[i]` to index `i`.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(const std::vector<T>& values)` | Clear and initialize the prefix; remaining positions are zero. | `O(n + log U)` |
| `set(i, x)` / `add(i, x)` | Assign / increment one position. | `O(log U)` |
| `add(l, r, x)` | Add `x` to the range. | `O(log U)` |
| `assign(l, r, x)` | Assign the range. | `O(log U)` amortized |
| `query_min(l, r)` / `query_max(l, r)` | Return a range extremum. | `O(log U)` |
| `where_min(l, r)` / `where_max(l, r)` | Return the leftmost extremum index. | `O(log U)` |
| `query_sum(l, r)` / `query_gcd(l, r)` | Return range sum / value GCD. | `O(log U)` |
| `get(i)` | Return one position. | `O(log U)` |
| `size()` / `empty()` | Return fixed domain size / `false`. | `O(1)` |

Here `U = 1,000,000,001` and the height is about 30. Each query computes only what it returns, so `query_sum` does no GCD or extremum work. GCD data is built on the first `query_gcd` call (`O(nodes)`), and until then updates do no GCD work. Range assignment can reclaim covered nodes; one call may reclaim `k` nodes, so the amortized bound accounts for node reclamation. Storage grows with the node-pool high-water mark.

## `domain` - dynamic weighted coordinate domain

Call `set_domain(l, r)` before other operations. Coordinates are signed 64-bit integers. The configured interval is closed, and resetting the domain clears all weights. Let `U = r - l + 1`.

| Method | Description | Complexity |
| --- | --- | --- |
| `set_domain(l, r)` | Set the domain and clear data. | `O(P)` |
| `set(x, v)` / `add(x, v)` | Assign / increment the weight at `x`. | `O(log U)` |
| `add(l, r, v)` | Add `v` to all weights in the interval. | `O(log U)` amortized |
| `assign(l, r, v)` | Assign all weights in the interval. | `O(log U)` amortized |
| `find_by_order(l, r, k)` | Find the k-th coordinate by weight, counting repetitions. | `O(log U)` |
| `find_by_rank(l, r, k)` | Find the k-th nonzero coordinate; each coordinate counts once. | `O(log U)` |
| `query_sum(l, r)` / `query_max(l, r)` | Return weight sum / maximum; implicit zeros count in the maximum. | `O(log U)` |
| `query_mark(l, r)` | Count coordinates with nonzero weight. | `O(log U)` |
| `lower_bound(l, r, x)` | First nonzero coordinate with weight at least `x`. | `O(log U)` |
| `upper_bound(l, r, x)` | First nonzero coordinate with weight strictly greater than `x`. | `O(log U)` |
| `count_less(l, r, x)` / `count_greater(l, r, x)` | Sum weights at coordinates below / above `x`. | `O(log U)` |
| `count(x)` | Return the weight at `x`. | `O(log U)` |
| `get_min()` / `get_max()` | Return the global smallest / largest nonzero coordinate. | `O(log U)` |

`P` is the old node-pool size when resetting the domain. Range updates can reclaim nodes and are amortized. Weights must remain non-negative. Negative increments are allowed only when the resulting weights stay non-negative. The order, rank, bound, and global-extremum methods return `std::optional<std::int64_t>`; check with `if (result)` and read the coordinate with `*result`.

## `persistent` - branchable versions

`init(values)` creates version `0`. Each update stores a new version and returns its `int` ID. An overload without a version uses the latest version; an overload with a version branches from that version. Old versions remain unchanged. Ranges are closed.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(const std::vector<T>& values)` | Build version `0`. | `O(n)` |
| `add(l, r, x)` / `add(v, l, r, x)` | Range add from latest / version `v`; returns new ID. | `O(log n)` |
| `assign(l, r, x)` / `assign(v, l, r, x)` | Range assignment from latest / version `v`; returns new ID. | `O(log n)` |
| `add(i, x)` | Point add on the latest version; returns new ID. From version `v`, use `add(v, i, i, x)`. | `O(log n)` |
| `set(i, x)` / `set(v, i, x)` | Point assignment from latest / version `v`; returns new ID. | `O(log n)` |
| `query_sum(l, r)` / `query_min(l, r)` / `query_max(l, r)` | Query the latest version. | `O(log n)` |
| `query_sum(v, l, r)` / `query_min(v, l, r)` / `query_max(v, l, r)` | Query version `v`. | `O(log n)` |
| `get(i)` / `get(v, i)` | Return one element of the latest version / version `v`. | `O(log n)` |
| `latest_version()` / `version_count()` | Return latest ID / stored version count. | `O(1)` |
| `size()` / `empty()` | Return sequence length / whether it is empty. | `O(1)` |

Initial storage is `O(n)`; each update adds `O(log n)` nodes. Version IDs are reset by `init`.

## `wavelet` - static order statistics

Initialize once; this type has no update methods. Let `sigma` be the number of distinct input values. The old kind name `kth` still compiles but gives a deprecation warning.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(const std::vector<T>& values)` | Build the static structure. | `O(n log sigma)` |
| `find_kmin(l, r, k)` / `find_kmax(l, r, k)` | Return the k-th smallest / largest value; `k` starts at 1 and counts duplicates. | `O(log sigma)` |
| `query_min(l, r)` / `query_max(l, r)` | Return the range minimum / maximum. | `O(log sigma)` |
| `median(l, r)` | Return the median. For an even length, integer `T` gives the smaller middle value; floating-point `T` gives the mean of the two. | `O(log sigma)` |
| `count(l, r, a, b)` | Count values in the closed value interval `[a, b]`. | `O(log sigma)` |
| `count_less(l, r, x)` / `count_greater(l, r, x)` | Count values `< x` / `> x`. | `O(log sigma)` |
| `count_equal(l, r, x)` | Count occurrences of `x` (the range frequency of `x`). | `O(log sigma)` |
| `prev_value(l, r, x)` | Largest value `< x`, or `std::nullopt`. | `O(log sigma)` |
| `next_value(l, r, x)` | Smallest value `>= x`, or `std::nullopt`. | `O(log sigma)` |
| `distinct(l, r)` | Count distinct values. | `O(log n)`; the first call builds in `O(n log n)` |
| `sum_of_kmin(l, r, k)` | Sum of the `k` smallest values, `0 <= k <= r - l + 1`. | `O(log sigma)`; the first `sum_of_*` call builds in `O(n log sigma)` |
| `sum_of_less(l, r, x)` | Sum of the values `< x`. | Same as `sum_of_kmin` |
| `query_mex(l, r)` | Return the smallest missing non-negative integer. | `O(log n)`; the first call builds in `O(n log n)` |
| `query_sum(l, r)` | Return the range sum using prefix sums. | `O(1)` |
| `size()` / `empty()` | Return sequence length / whether it is empty. | `O(1)` |

Values are compressed and stored in a wavelet matrix (`n log sigma` bits plus counts), so k-th and count queries scan a few contiguous bit words per level. Three optional structures are built on the first call that needs them, so code that never uses them pays nothing:

- `sum_of_kmin` / `sum_of_less`: per-level prefix sums, `n log sigma` values of `T`.
- `distinct`: a second wavelet matrix over each position's previous occurrence.
- `query_mex`: a persistent tree over the values `[0, n]`. Values outside `[0, n]` or non-integers never affect the mex.

Choose `T` wide enough for the sums. A typical use of `sum_of_kmin` is the cost of moving every value in a range to the median:

```cpp
Segment_tree<long long, wavelet> w(a);
int len = r - l + 1, below = len / 2;
long long m = w.median(l, r);
long long cost = m * below - w.sum_of_kmin(l, r, below)
               + (w.query_sum(l, r) - w.sum_of_kmin(l, r, below)) - m * (len - below);
```

## `xy_plane` - dynamic 2D point values

Set both closed signed 64-bit coordinate domains with `set_domain`, or set the axes separately. Any domain setter clears stored points. The structure uses a dynamic segment tree over x; each outer node keeps an AVL tree over the y-coordinates present below it. Let `X` be the x-domain length and `P` the number of currently nonzero points.

| Method | Description | Complexity |
| --- | --- | --- |
| `set_domain(x1, x2, y1, y2)` | Set both domains and clear data. | `O(S)` |
| `set_x_domain(l, r)` / `set_y_domain(l, r)` | Set one domain and clear data. | `O(S)` |
| `assign(x, y, v)` | Assign one point. | `O(log(X + 1) log(P + 1))` |
| `add(x, y, v)` | Increment one point. | `O(log(X + 1) log(P + 1))` |
| `query_sum(x1, x2, y1, y2)` | Sum a closed rectangle. | `O(log(X + 1) log(P + 1))` |
| `query_mark(x1, x2, y1, y2)` | Count nonzero points in a rectangle. | `O(log(X + 1) log(P + 1))` |
| `query_max(x1, x2, y1, y2)` | Rectangle maximum; empty cells count as zero. | `O(log(X + 1) log(P + 1))` |

`S` is the combined size of the existing node pools when resetting a domain. Each active point is represented in the y-AVL trees along its outer x path, so storage is `O(P_peak log(X + 1))` rather than allocating a full sparse y-tree at every outer node; freed nodes are reused until the domain is reset. `P_peak` is the largest number of nonzero points held since the last domain reset. AVL balancing gives deterministic logarithmic height. Queries require `x1 <= x2` and `y1 <= y2`.

## `beats` - Segment Tree Beats

This type tracks current extrema, not historical extrema. `second_min` and `second_max` mean the strict second distinct values.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(const std::vector<T>& values)` | Build the sequence. | `O(n)` |
| `chmin(l, r, x)` / `chmax(l, r, x)` | Clamp range values from above / below. | Amortized; sequence-dependent |
| `add(l, r, x)` / `assign(l, r, x)` | Range add / range assignment. | `O(log n)` |
| `set(i, x)` / `add(i, x)` | Point assignment / point add. | `O(log n)` |
| `query_sum(l, r)` / `query_min(l, r)` / `query_max(l, r)` | Query range aggregates. | `O(log n)` |
| `get(i)` | Return one element. | `O(log n)` |
| `min_count(l, r)` / `max_count(l, r)` | Count occurrences of the range minimum / maximum. | `O(log n)` |
| `second_min(l, r)` / `second_max(l, r)` | Return strict second extrema, or `std::nullopt`. | `O(log n)` |
| `size()` / `empty()` | Return sequence length / whether it is empty. | `O(1)` |

`chmin` and `chmax` are not guaranteed `O(log n)` per call; their complexity is amortized over an operation sequence. Storage is `O(n)`.

## `coverage` - compressed interval coverage

Initialize with strictly increasing coordinate boundaries. Leaf `i` represents the half-open interval `[coordinates[i], coordinates[i + 1])`; updates use closed indices of these elementary intervals. The tree tracks how many active ranges cover each interval and reports the total covered coordinate length. This is intended for sweep-line algorithms such as area of union of rectangles.

| Method | Description | Complexity |
| --- | --- | --- |
| `init(boundaries)` | Replace the boundaries and clear all coverage. | `O(n)` |
| `add(l, r, delta)` | Add `delta` coverage to compressed intervals `[l, r]`. | `O(log n)` |
| `add_segment(x1, x2, delta)` | Same, in real coordinates: cover `[x1, x2)`. Both must be boundaries. | `O(log n)` |
| `query_covered_length()` | Return the total covered coordinate length. | `O(1)` |
| `size()` / `empty()` | Return the number of elementary intervals / whether it is zero. | `O(1)` |

Here `n = boundaries.size() - 1`. The boundaries must be strictly increasing; with `LOCAL` or `ZZ_LIBRARY_DEBUG`, `init` checks this and `add` checks its interval. Pair removals with earlier additions over the same interval so coverage counts remain non-negative. Storage is `O(n)`.

```cpp
#include <bits/stdc++.h>
#include <seg_tree/coverage>

int main() {
    std::vector<long long> ys{0, 2, 7, 10};
    zzlib::Segment_tree<long long, zzlib::coverage> seg(ys);

    seg.add(0, 1, 1); // Covers [0, 7).
    long long length = seg.query_covered_length(); // 7
    seg.add(0, 1, -1);
    seg.add_segment(2, 10, 1); // Covers [2, 10) using the coordinates directly.
}
```

## `monoid_tree` - iterative monoid tree

`zzlib::monoid_tree<T, op, e>` stores a sequence of `T` values and combines them with the associative operation `op`; `e()` supplies its identity. Both `op` and `e` are compile-time function arguments. `op` must preserve operand order, so this tree supports non-commutative monoids such as function composition. Ranges are closed, and `prod(l, l - 1)` is the empty product.

| Method | Description | Complexity |
| --- | --- | --- |
| `monoid_tree(values)` / `monoid_tree(n)` | Initialize from values or create `n` identity elements. | `O(n)` |
| `init(values)` / `init(n)` | Replace the sequence; `init(n)` fills it with `e()`. | `O(n)` |
| `set(i, x)` | Replace one element. | `O(log n)` |
| `get(i)` | Return one element. | `O(1)` |
| `prod(l, r)` | Return the ordered product over `[l, r]`. | `O(log n)` |
| `all_prod()` | Return the product of the entire sequence. | `O(1)` |
| `max_right(l, predicate)` | Find the last inclusive endpoint whose product from `l` satisfies the predicate. | `O(log n)` |
| `min_left(r, predicate)` | Find the first inclusive start whose product through `r` satisfies the predicate. | `O(log n)` |
| `size()` / `empty()` | Return sequence length / whether it is empty. | `O(1)` |

For boundary searches, `predicate(e())` must be true, and once the predicate becomes false while extending the range, it must remain false. `max_right` returns `l - 1` if no element can be included and `n - 1` if the entire suffix is valid. `min_left` returns `r + 1` if no element can be included and `0` if the entire prefix is valid. A default-constructed tree is empty and has `e()` as its `all_prod()`.

```cpp
#include <bits/stdc++.h>
#include <seg_tree/monoid_tree>

std::string concatenate(std::string left, std::string right) {
    return left + right;
}

std::string empty_string() {
    return {};
}

int main() {
    using Tree = zzlib::monoid_tree<std::string, concatenate, empty_string>;
    Tree tree(std::vector<std::string>{"a", "b", "c"});

    tree.set(1, "x");
    std::string middle = tree.prod(1, 2); // "xc"
    int right = tree.max_right(0, [](const std::string& s) { return s.size() <= 2; }); // 1
}
```

## Example: default and explicit tag

```cpp
#include <bits/stdc++.h>
#include <magic_tree>

int main() {
    // Omitting Type selects zkw.
    zzlib::Segment_tree<long long> fixed;
    fixed.init({3, 1, 4, 1});

    // The second template argument selects another implementation.
    zzlib::Segment_tree<long long, zzlib::lazy> dynamic;
    dynamic.init({3, 1, 4, 1});
    dynamic.add(1, 2, 5);
    long long answer = dynamic.query_sum(0, 3);
}
```
