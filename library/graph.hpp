#ifndef ZZ_LIBRARY_GRAPH_HPP
#define ZZ_LIBRARY_GRAPH_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

// Vertices are 0-based. Every traversal is iterative, so a path of 10^6 vertices is fine.

// ───────────── LCA by binary lifting ─────────────

// Rooted tree (or forest) with weighted edges; W = int gives plain edge counts.
//   lca_tree<long long> t(n); t.add_edge(u, v, w); t.lca(u, v);
// The first query roots the tree at 0; call build(root) first for another root.
template<class W = long long>
class lca_tree {
    int n_ = 0;
    int log_ = 1;
    int root_ = 0;
    std::vector<std::vector<std::pair<int, W>>> adj_;
    // Built lazily by the first query, hence mutable.
    mutable std::vector<int> depth_;
    mutable std::vector<W> dist_;          // weighted distance from the root of its tree
    mutable std::vector<int> up_;          // up_[k * n + v] = 2^k-th ancestor of v (root maps to itself)
    mutable std::vector<int> root_of_;
    mutable bool built_ = false;

    int up(int k, int v) const { return up_[static_cast<std::size_t>(k) * static_cast<std::size_t>(n_) + static_cast<std::size_t>(v)]; }

    void check_vertex(int v) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (v < 0 || v >= n_) throw std::out_of_range("zzlib::lca_tree: vertex out of range");
#else
        (void)v;
#endif
        if (!built_) build_tables();
    }

public:
    lca_tree() = default;
    explicit lca_tree(int n) { init(n); }

    void init(int n) {
        n_ = n;
        log_ = 1;
        while ((1 << log_) < std::max(n, 1)) ++log_;
        adj_.assign(static_cast<std::size_t>(n), {});
        built_ = false;
    }

    void add_edge(int u, int v, W w = W(1)) {
#ifdef ZZ_LIBRARY_DEBUG
        if (u < 0 || u >= n_ || v < 0 || v >= n_) throw std::out_of_range("zzlib::lca_tree: vertex out of range");
#endif
        adj_[static_cast<std::size_t>(u)].emplace_back(v, w);
        adj_[static_cast<std::size_t>(v)].emplace_back(u, w);
        built_ = false;
    }

    // Root the tree at root (queries do this with root 0 if you never call it). Vertices it
    // cannot reach become roots of their own trees, so a forest works too (lca across trees is -1).
    void build(int root = 0) {
        root_ = root;
        build_tables();
    }

private:
    void build_tables() const {
        const int root = root_;
        depth_.assign(static_cast<std::size_t>(n_), -1);
        dist_.assign(static_cast<std::size_t>(n_), W());
        root_of_.assign(static_cast<std::size_t>(n_), -1);
        up_.assign(static_cast<std::size_t>(log_) * static_cast<std::size_t>(n_), 0);
        std::vector<int> order;
        order.reserve(static_cast<std::size_t>(n_));
        const auto bfs = [&](int r) {
            depth_[static_cast<std::size_t>(r)] = 0;
            root_of_[static_cast<std::size_t>(r)] = r;
            up_[static_cast<std::size_t>(r)] = r;
            std::size_t head = order.size();
            order.push_back(r);
            for (; head < order.size(); ++head) {
                const int v = order[head];
                for (const auto& [to, w] : adj_[static_cast<std::size_t>(v)]) {
                    if (depth_[static_cast<std::size_t>(to)] != -1) continue;
                    depth_[static_cast<std::size_t>(to)] = depth_[static_cast<std::size_t>(v)] + 1;
                    dist_[static_cast<std::size_t>(to)] = dist_[static_cast<std::size_t>(v)] + w;
                    root_of_[static_cast<std::size_t>(to)] = r;
                    up_[static_cast<std::size_t>(to)] = v;
                    order.push_back(to);
                }
            }
        };
        if (n_ > 0) {
#ifdef ZZ_LIBRARY_DEBUG
            if (root < 0 || root >= n_) throw std::out_of_range("zzlib::lca_tree: root out of range");
#endif
            bfs(root);
            for (int v = 0; v < n_; ++v) {
                if (depth_[static_cast<std::size_t>(v)] == -1) bfs(v);
            }
        }
        for (int k = 1; k < log_; ++k) {
            int* cur = up_.data() + static_cast<std::size_t>(k) * static_cast<std::size_t>(n_);
            const int* prev = cur - n_;
            for (int v = 0; v < n_; ++v) cur[v] = prev[prev[v]];
        }
        built_ = true;
    }

public:
    int size() const { return n_; }
    int depth(int v) const { check_vertex(v); return depth_[static_cast<std::size_t>(v)]; }
    int parent(int v) const { check_vertex(v); return v == root_of_[static_cast<std::size_t>(v)] ? -1 : up(0, v); }
    int root_of(int v) const { check_vertex(v); return root_of_[static_cast<std::size_t>(v)]; }

    // Ancestor k steps above v, or -1 if k > depth(v).
    int kth_ancestor(int v, int k) const {
        check_vertex(v);
        if (k < 0 || k > depth_[static_cast<std::size_t>(v)]) return -1;
        for (int i = 0; k; ++i, k >>= 1) {
            if (k & 1) v = up(i, v);
        }
        return v;
    }

    int lca(int u, int v) const {
        check_vertex(u);
        check_vertex(v);
        if (root_of_[static_cast<std::size_t>(u)] != root_of_[static_cast<std::size_t>(v)]) return -1;
        if (depth_[static_cast<std::size_t>(u)] < depth_[static_cast<std::size_t>(v)]) std::swap(u, v);
        u = kth_ancestor(u, depth_[static_cast<std::size_t>(u)] - depth_[static_cast<std::size_t>(v)]);
        if (u == v) return u;
        for (int k = log_ - 1; k >= 0; --k) {
            if (up(k, u) != up(k, v)) {
                u = up(k, u);
                v = up(k, v);
            }
        }
        return up(0, u);
    }

    // Number of edges on the path; -1 if u and v are in different trees.
    int edge_count(int u, int v) const {
        const int a = lca(u, v);
        if (a < 0) return -1;
        return depth_[static_cast<std::size_t>(u)] + depth_[static_cast<std::size_t>(v)] - 2 * depth_[static_cast<std::size_t>(a)];
    }

    // Sum of edge weights on the path (u and v must be in the same tree).
    W dist(int u, int v) const {
        const int a = lca(u, v);
#ifdef ZZ_LIBRARY_DEBUG
        if (a < 0) throw std::invalid_argument("zzlib::lca_tree::dist: vertices are in different trees");
#endif
        return dist_[static_cast<std::size_t>(u)] + dist_[static_cast<std::size_t>(v)] - dist_[static_cast<std::size_t>(a)] - dist_[static_cast<std::size_t>(a)];
    }

    // The k-th vertex on the path from u to v (k = 0 is u), or -1 if the path is shorter.
    int jump(int u, int v, int k) const {
        const int a = lca(u, v);
        if (a < 0 || k < 0) return -1;
        const int du = depth_[static_cast<std::size_t>(u)] - depth_[static_cast<std::size_t>(a)];
        const int dv = depth_[static_cast<std::size_t>(v)] - depth_[static_cast<std::size_t>(a)];
        if (k <= du) return kth_ancestor(u, k);
        if (k <= du + dv) return kth_ancestor(v, du + dv - k);
        return -1;
    }

    // Whether a is an ancestor of v (a vertex is its own ancestor).
    bool is_ancestor(int a, int v) const {
        check_vertex(a);
        check_vertex(v);
        const int d = depth_[static_cast<std::size_t>(v)] - depth_[static_cast<std::size_t>(a)];
        return d >= 0 && root_of_[static_cast<std::size_t>(a)] == root_of_[static_cast<std::size_t>(v)] && kth_ancestor(v, d) == a;
    }
};

// ───────────── Dijkstra ─────────────

template<class W>
struct shortest_paths {
    static constexpr W INF = std::numeric_limits<W>::max();
    std::vector<W> dist;      // INF when unreachable
    std::vector<int> parent;  // previous vertex on a shortest path; -1 for the source and unreachable

    bool reachable(int v) const { return dist[static_cast<std::size_t>(v)] != INF; }

    // Vertices from the source to v; empty if v is unreachable.
    std::vector<int> path(int v) const {
        std::vector<int> result;
        if (!reachable(v)) return result;
        for (; v != -1; v = parent[static_cast<std::size_t>(v)]) result.push_back(v);
        std::reverse(result.begin(), result.end());
        return result;
    }
};

// Non-negative weights. adj[u] holds (v, w) pairs. O((n + m) log m).
template<class W>
shortest_paths<W> dijkstra(const std::vector<std::vector<std::pair<int, W>>>& adj, const std::vector<int>& sources) {
    const int n = static_cast<int>(adj.size());
    shortest_paths<W> res;
    res.dist.assign(static_cast<std::size_t>(n), shortest_paths<W>::INF);
    res.parent.assign(static_cast<std::size_t>(n), -1);
    using item = std::pair<W, int>;
    std::priority_queue<item, std::vector<item>, std::greater<item>> pq;
    for (int s : sources) {
        if (res.dist[static_cast<std::size_t>(s)] != W()) {
            res.dist[static_cast<std::size_t>(s)] = W();
            pq.emplace(W(), s);
        }
    }
    while (!pq.empty()) {
        const auto [d, u] = pq.top();
        pq.pop();
        if (d != res.dist[static_cast<std::size_t>(u)]) continue;
        for (const auto& [v, w] : adj[static_cast<std::size_t>(u)]) {
#ifdef ZZ_LIBRARY_DEBUG
            if (w < W()) throw std::invalid_argument("zzlib::dijkstra: negative edge weight");
#endif
            const W nd = d + w;
            if (nd < res.dist[static_cast<std::size_t>(v)]) {
                res.dist[static_cast<std::size_t>(v)] = nd;
                res.parent[static_cast<std::size_t>(v)] = u;
                pq.emplace(nd, v);
            }
        }
    }
    return res;
}

template<class W>
shortest_paths<W> dijkstra(const std::vector<std::vector<std::pair<int, W>>>& adj, int source) {
    return dijkstra(adj, std::vector<int>{source});
}

// ───────────── Topological sort ─────────────

namespace detail {

// An adjacency entry is either a target vertex or a (target, weight) pair.
inline int edge_target(int v) { return v; }
template<class W>
int edge_target(const std::pair<int, W>& e) { return e.first; }

} // namespace detail

// Kahn's algorithm on a directed graph. Returns an order of all n vertices, or an empty
// vector when there is a cycle. Among valid orders it returns the one Kahn's FIFO gives;
// pass smallest_first = true for the lexicographically smallest order (O((n + m) log n)).
template<class E>
std::vector<int> topological_sort(const std::vector<std::vector<E>>& adj, bool smallest_first = false) {
    const int n = static_cast<int>(adj.size());
    std::vector<int> indeg(static_cast<std::size_t>(n), 0), order;
    order.reserve(static_cast<std::size_t>(n));
    for (const auto& out : adj) {
        for (const E& e : out) ++indeg[static_cast<std::size_t>(detail::edge_target(e))];
    }
    if (smallest_first) {
        std::priority_queue<int, std::vector<int>, std::greater<int>> pq;
        for (int v = 0; v < n; ++v) {
            if (!indeg[static_cast<std::size_t>(v)]) pq.push(v);
        }
        while (!pq.empty()) {
            const int u = pq.top();
            pq.pop();
            order.push_back(u);
            for (const E& e : adj[static_cast<std::size_t>(u)]) {
                const int v = detail::edge_target(e);
                if (!--indeg[static_cast<std::size_t>(v)]) pq.push(v);
            }
        }
    } else {
        for (int v = 0; v < n; ++v) {
            if (!indeg[static_cast<std::size_t>(v)]) order.push_back(v);
        }
        for (std::size_t head = 0; head < order.size(); ++head) {
            for (const E& e : adj[static_cast<std::size_t>(order[head])]) {
                const int v = detail::edge_target(e);
                if (!--indeg[static_cast<std::size_t>(v)]) order.push_back(v);
            }
        }
    }
    if (static_cast<int>(order.size()) != n) order.clear();
    return order;
}

inline std::vector<int> topological_sort(const std::vector<std::vector<int>>& adj, bool smallest_first = false) {
    return topological_sort<int>(adj, smallest_first);
}

// ───────────── Strongly connected components (Tarjan) ─────────────

struct scc_result {
    int count = 0;
    // id[v] = component of v. Components are numbered in topological order of the
    // condensation: every edge u -> v satisfies id[u] <= id[v].
    std::vector<int> id;

    std::vector<std::vector<int>> groups() const {
        std::vector<std::vector<int>> result(static_cast<std::size_t>(count));
        for (int v = 0; v < static_cast<int>(id.size()); ++v) result[static_cast<std::size_t>(id[static_cast<std::size_t>(v)])].push_back(v);
        return result;
    }

    // The condensation DAG, edges deduplicated.
    template<class E>
    std::vector<std::vector<int>> condensation(const std::vector<std::vector<E>>& adj) const {
        std::vector<std::vector<int>> dag(static_cast<std::size_t>(count));
        for (int u = 0; u < static_cast<int>(adj.size()); ++u) {
            for (const E& e : adj[static_cast<std::size_t>(u)]) {
                const int a = id[static_cast<std::size_t>(u)], b = id[static_cast<std::size_t>(detail::edge_target(e))];
                if (a != b) dag[static_cast<std::size_t>(a)].push_back(b);
            }
        }
        for (auto& out : dag) {
            std::sort(out.begin(), out.end());
            out.erase(std::unique(out.begin(), out.end()), out.end());
        }
        return dag;
    }
};

template<class E>
scc_result scc(const std::vector<std::vector<E>>& adj) {
    const int n = static_cast<int>(adj.size());
    std::vector<int> low(static_cast<std::size_t>(n)), ord(static_cast<std::size_t>(n), -1), id(static_cast<std::size_t>(n), -1);
    std::vector<int> stack, call;  // Tarjan's stack, and the DFS call stack
    std::vector<std::size_t> edge(static_cast<std::size_t>(n), 0);
    stack.reserve(static_cast<std::size_t>(n));
    int timer = 0, groups = 0;
    for (int s = 0; s < n; ++s) {
        if (ord[static_cast<std::size_t>(s)] != -1) continue;
        call.push_back(s);
        while (!call.empty()) {
            const int v = call.back();
            const std::size_t vi = static_cast<std::size_t>(v);
            if (edge[vi] == 0 && ord[vi] == -1) {
                ord[vi] = low[vi] = timer++;
                stack.push_back(v);
            }
            if (edge[vi] < adj[vi].size()) {
                const int to = detail::edge_target(adj[vi][edge[vi]++]);
                const std::size_t ti = static_cast<std::size_t>(to);
                if (ord[ti] == -1) call.push_back(to);
                else if (id[ti] == -1) low[vi] = std::min(low[vi], ord[ti]);
                continue;
            }
            call.pop_back();
            if (!call.empty()) {
                const std::size_t pi = static_cast<std::size_t>(call.back());
                low[pi] = std::min(low[pi], low[vi]);
            }
            if (low[vi] == ord[vi]) {
                while (true) {
                    const int u = stack.back();
                    stack.pop_back();
                    id[static_cast<std::size_t>(u)] = groups;
                    if (u == v) break;
                }
                ++groups;
            }
        }
    }
    // Tarjan finishes sinks first; flip so ids follow topological order.
    for (int& x : id) x = groups - 1 - x;
    return {groups, std::move(id)};
}

inline scc_result scc(const std::vector<std::vector<int>>& adj) {
    return scc<int>(adj);
}

// ───────────── graph: one object for all of the above ─────────────

//   graph<long long> g(n);          // W = edge weight type; plain edges weigh 1
//   g.add_edge(u, v, w);            // undirected
//   g.add_directed_edge(u, v, w);   // one way
//   auto sp = g.dijkstra(s);  auto order = g.topological_sort();  auto c = g.scc();
template<class W = long long>
class graph {
    std::vector<std::vector<std::pair<int, W>>> adj_;

    void check_vertex(int v) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (v < 0 || v >= size()) throw std::out_of_range("zzlib::graph: vertex out of range");
#else
        (void)v;
#endif
    }

public:
    graph() = default;
    explicit graph(int n) : adj_(static_cast<std::size_t>(n)) {}

    int size() const { return static_cast<int>(adj_.size()); }

    void add_edge(int u, int v, W w = W(1)) {
        check_vertex(u);
        check_vertex(v);
        adj_[static_cast<std::size_t>(u)].emplace_back(v, w);
        if (u != v) adj_[static_cast<std::size_t>(v)].emplace_back(u, w);
    }

    void add_directed_edge(int u, int v, W w = W(1)) {
        check_vertex(u);
        check_vertex(v);
        adj_[static_cast<std::size_t>(u)].emplace_back(v, w);
    }

    // Neighbors of u as (vertex, weight) pairs: for (auto [v, w] : g[u]).
    const std::vector<std::pair<int, W>>& operator[](int u) const { return adj_[static_cast<std::size_t>(u)]; }
    const std::vector<std::vector<std::pair<int, W>>>& adjacency() const { return adj_; }

    shortest_paths<W> dijkstra(int source) const { return ::zzlib::dijkstra(adj_, source); }
    shortest_paths<W> dijkstra(const std::vector<int>& sources) const { return ::zzlib::dijkstra(adj_, sources); }
    std::vector<int> topological_sort(bool smallest_first = false) const { return ::zzlib::topological_sort(adj_, smallest_first); }
    scc_result scc() const { return ::zzlib::scc(adj_); }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_GRAPH_HPP
