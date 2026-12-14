# Graph Basics

## Include

Include `<bits/stdc++.h>` before the library. The extensionless header
`<graph>` includes `graph.hpp`. Everything is in `zzlib`. Vertices are
zero-based. Every traversal is iterative, so a path-shaped graph of `10^6`
vertices does not overflow the stack.

```cpp
#include <bits/stdc++.h>
#include <graph>

using namespace zzlib;

int main() {
    graph<long long> g(4);          // vertices 0..3, edge weights are long long
    g.add_edge(0, 1, 5);            // undirected
    g.add_directed_edge(1, 2, 2);   // one way; the weight may be left out (it is then 1)
    auto sp = g.dijkstra(0);
    long long d = sp.dist[2];       // 7
    auto route = sp.path(2);        // {0, 1, 2}

    lca_tree<long long> tree(5);
    tree.add_edge(0, 1, 3);
    tree.add_edge(1, 2, 4);
    long long t = tree.dist(0, 2);  // 7; no build() needed, root is 0
}
```

Define `LOCAL` or `ZZ_LIBRARY_DEBUG` to check vertex indices and negative
Dijkstra weights.

## `graph` - one object for everything

`graph<W>` (default `W = long long`) holds an adjacency list of
`(vertex, weight)` pairs and runs the algorithms below on itself.

| Method | Description |
| --- | --- |
| `graph<W> g(n)` | `n` vertices, `0..n-1`, no edges. |
| `add_edge(u, v, w = 1)` | Undirected edge. |
| `add_directed_edge(u, v, w = 1)` | Edge from `u` to `v` only. |
| `g[u]` | Neighbors of `u`: `for (auto [v, w] : g[u])`. |
| `size()` / `adjacency()` | Vertex count / the whole adjacency list. |
| `dijkstra(s)` / `dijkstra({s1, s2, ...})` | Shortest paths, described below. |
| `topological_sort(smallest_first = false)` | Described below. |
| `scc()` | Described below. |

The free functions `dijkstra(adj, s)`, `topological_sort(adj)` and `scc(adj)`
also work directly on your own `std::vector<std::vector<int>>` or
`std::vector<std::vector<std::pair<int, W>>>`.

## LCA (binary lifting)

`lca_tree<W>` stores an undirected tree with edge weights of type `W`
(default `long long`; `add_edge(u, v)` uses weight `1`). `build(root)` roots
it; vertices the root cannot reach become roots of their own trees, so forests
work, and queries across trees return `-1`. You do not have to call `build`:
the first query roots the tree at `0`. Adding an edge after that rebuilds on
the next query.

| Method | Description | Complexity |
| --- | --- | --- |
| `lca_tree(n)` / `init(n)` | `n` vertices, no edges. | `O(n)` |
| `add_edge(u, v, w = 1)` | Add an undirected edge. | `O(1)` |
| `build(root = 0)` | Optional: root the tree at another vertex. Queries build with root `0` otherwise. | `O(n log n)` |
| `lca(u, v)` | Lowest common ancestor, or `-1` across trees. | `O(log n)` |
| `depth(v)` / `parent(v)` / `root_of(v)` | Edge depth / parent (`-1` for a root) / root of `v`'s tree. | `O(1)` |
| `kth_ancestor(v, k)` | Ancestor `k` steps up, or `-1` when `k > depth(v)`. | `O(log n)` |
| `edge_count(u, v)` | Number of edges on the path, or `-1` across trees. | `O(log n)` |
| `dist(u, v)` | Sum of edge weights on the path. | `O(log n)` |
| `jump(u, v, k)` | The `k`-th vertex on the path from `u` to `v` (`k = 0` is `u`), or `-1`. | `O(log n)` |
| `is_ancestor(a, v)` | Whether `a` is an ancestor of `v` (including `a == v`). | `O(log n)` |

## Dijkstra

`dijkstra(adj, source)` or `dijkstra(adj, {sources...})` takes
`std::vector<std::vector<std::pair<int, W>>>` with non-negative weights and
returns `shortest_paths<W>`. Complexity is `O((n + m) log m)`.

| Member | Description |
| --- | --- |
| `dist[v]` | Shortest distance, or `shortest_paths<W>::INF` (the maximum of `W`) when unreachable. |
| `parent[v]` | Previous vertex on a shortest path; `-1` for sources and unreachable vertices. |
| `reachable(v)` | Whether `dist[v]` is finite. |
| `path(v)` | Vertices from a source to `v`; empty when unreachable. |

## Topological sort

`topological_sort(adj)` returns all `n` vertices in an order where every edge
goes forward, or an empty vector when the graph has a cycle (Kahn's
algorithm, `O(n + m)`). `topological_sort(adj, true)` returns the
lexicographically smallest order in `O((n + m) log n)`.

## Strongly connected components

`scc(adj)` runs Tarjan's algorithm in `O(n + m)` and returns `scc_result`:

| Member | Description |
| --- | --- |
| `count` | Number of components. |
| `id[v]` | Component of `v`. Components are numbered in topological order: every edge `u -> v` has `id[u] <= id[v]`. |
| `groups()` | Vertices of each component, ascending. |
| `condensation(adj)` | The component DAG with duplicate edges removed. |
