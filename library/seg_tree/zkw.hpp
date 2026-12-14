#ifndef ZZ_LIBRARY_SEG_TREE_ZKW_HPP
#define ZZ_LIBRARY_SEG_TREE_ZKW_HPP

#include "core.hpp"

namespace zzlib {

template <class T>
class Segment_tree<T, zkw> {
private:
    // Everything an update or a min/max/sum query touches lives in one node,
    // so each step of a walk hits a single cache line instead of many arrays.
    struct Node {
        T minimum{};
        T maximum{};
        T sum{};
        // Pending tag for the children: "assign tag" when has_assign is set,
        // otherwise "add tag". An add on top of an assign folds into the same value.
        T tag{};
        int min_index = -1;
        int max_index = -1;
        int length = 0;
        unsigned char has_assign = 0;
    };

    // GCD data is only built the first time query_gcd is called, so code that
    // never asks for a GCD pays nothing for it.
    // gcd(values[l..r]) = gcd(first, gcd of adjacent differences); differences
    // survive range addition unchanged.
    struct Gcd_node {
        T first{};
        T last{};
        T diff_gcd{};
    };

    int n = 0;
    int tree_size = 1;
    int height = 0;
    // True once any tag may sit on an internal node. Until then, queries and
    // point updates skip pushing tags down entirely.
    bool tagged = false;
    bool gcd_enabled = false;

    std::vector<Node> tree;
    std::vector<Gcd_node> gcd_tree;

    static T absolute(const T& value) {
        return value < T() ? -value : value;
    }

    static T gcd(T left, T right) {
        if constexpr (std::is_integral_v<T> && sizeof(T) <= sizeof(unsigned long long)) {
            // Branch-light binary GCD: shifts and subtractions instead of division.
            using U = unsigned long long;
            using S = long long;
            U a = left < 0 ? U(0) - U(left) : U(left);
            U b = right < 0 ? U(0) - U(right) : U(right);
            if (!a) return T(b);
            if (!b) return T(a);
            int a_zeros = __builtin_ctzll(a);
            const int b_zeros = __builtin_ctzll(b);
            const int shift = a_zeros < b_zeros ? a_zeros : b_zeros;
            b >>= b_zeros;
            while (true) {
                a >>= a_zeros;
                const S difference = static_cast<S>(b - a);
                if (!difference) break;  // a == b is the answer; ctz(0) is undefined
                a_zeros = __builtin_ctzll(static_cast<U>(difference));
                b = a < b ? a : b;
                a = static_cast<U>(difference < 0 ? -difference : difference);
            }
            return T(b << shift);
        } else {
            left = absolute(left);
            right = absolute(right);
            while (right != T()) {
                T remainder = left % right;
                left = right;
                right = remainder;
            }
            return left;
        }
    }

#ifdef ZZ_LIBRARY_DEBUG
    void check_range(int left, int right) const {
        if (left < 0 || right >= n || left > right) {
            throw std::out_of_range("zzlib::Segment_tree< T, zkw >: invalid range");
        }
    }

    void check_index(int index) const {
        if (index < 0 || index >= n) {
            throw std::out_of_range("zzlib::Segment_tree< T, zkw >: index out of range");
        }
    }
#endif

    int first_index(int node) const {
        const int level = height - (31 - __builtin_clz(static_cast<unsigned>(node)));
        return (node << level) - tree_size;
    }

    void apply_assign(int node, const T& value) {
        Node& x = tree[node];
        x.minimum = value;
        x.maximum = value;
        x.sum = value * T(x.length);
        x.min_index = x.max_index = first_index(node);
        x.tag = value;
        x.has_assign = 1;
        if (gcd_enabled) {
            Gcd_node& g = gcd_tree[node];
            g.first = value;
            g.last = value;
            g.diff_gcd = T();
        }
    }

    void apply_add(int node, const T& value) {
        Node& x = tree[node];
        x.minimum += value;
        x.maximum += value;
        x.sum += value * T(x.length);
        x.tag += value;
        if (gcd_enabled) {
            Gcd_node& g = gcd_tree[node];
            g.first += value;
            g.last += value;
        }
    }

    void push_down(int node) {
        Node& x = tree[node];
        if (x.has_assign) {
            apply_assign(node << 1, x.tag);
            apply_assign(node << 1 | 1, x.tag);
            x.has_assign = 0;
            x.tag = T();
        } else if (x.tag != T()) {
            apply_add(node << 1, x.tag);
            apply_add(node << 1 | 1, x.tag);
            x.tag = T();
        }
    }

    void pull_gcd(int node) {
        const int left = node << 1;
        Gcd_node& g = gcd_tree[node];
        const Gcd_node& a = gcd_tree[left];
        if (!tree[left | 1].length) {
            g = a;
            return;
        }
        const Gcd_node& b = gcd_tree[left | 1];
        g.first = a.first;
        g.last = b.last;
        // Once a GCD reaches 1 it stays 1, so skip the remaining work.
        T result = gcd(a.diff_gcd, b.diff_gcd);
        if (result != T(1)) result = gcd(result, a.last - b.first);
        g.diff_gcd = result;
    }

    void pull_up(int node) {
        const int left = node << 1;
        Node& x = tree[node];
        const Node& a = tree[left];
        const Node& b = tree[left | 1];

        // Padding only exists on the right, so an empty right child means the
        // node is exactly its left child.
        if (!b.length) {
            x.minimum = a.minimum;
            x.maximum = a.maximum;
            x.sum = a.sum;
            x.min_index = a.min_index;
            x.max_index = a.max_index;
        } else {
            x.sum = a.sum + b.sum;
            if (a.minimum <= b.minimum) {
                x.minimum = a.minimum;
                x.min_index = a.min_index;
            } else {
                x.minimum = b.minimum;
                x.min_index = b.min_index;
            }
            if (a.maximum >= b.maximum) {
                x.maximum = a.maximum;
                x.max_index = a.max_index;
            } else {
                x.maximum = b.maximum;
                x.max_index = b.max_index;
            }
        }
        if (gcd_enabled) pull_gcd(node);
    }

    // Push tags on the root-to-leaf paths of both boundary leaves.
    void push_paths(int left_leaf, int right_leaf) {
        for (int level = height; level >= 1; --level) {
            const int a = left_leaf >> level;
            const int b = right_leaf >> level;
            push_down(a);
            if (b != a) push_down(b);
        }
    }

    void pull_path(int left_node, int right_node) {
        for (int level = 1; level <= height; ++level) {
            int pulled = 0;
            if (((left_node >> level) << level) != left_node) {
                pulled = left_node >> level;
                pull_up(pulled);
            }
            if (((right_node >> level) << level) != right_node) {
                const int node = (right_node - 1) >> level;
                if (node != pulled) pull_up(node);
            }
        }
    }

    void prepare_query(int left_node, int right_node) {
        if (tagged) push_paths(left_node, right_node - 1);
    }

    template <bool Assignment>
    void point_update(int index, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        int node = index + tree_size;
        if (tagged) push_paths(node, node);
        if constexpr (Assignment) apply_assign(node, value);
        else apply_add(node, value);
        while (node >>= 1) pull_up(node);
    }

    template <bool Assignment>
    void range_update(int left, int right, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        if (left == right) {
            point_update<Assignment>(left, value);
            return;
        }

        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        const int original_left = left_node;
        const int original_right = right_node;

        if (tagged) push_paths(left_node, right_node - 1);
        tagged = true;

        while (left_node < right_node) {
            if (left_node & 1) {
                if constexpr (Assignment) apply_assign(left_node, value);
                else apply_add(left_node, value);
                ++left_node;
            }
            if (right_node & 1) {
                --right_node;
                if constexpr (Assignment) apply_assign(right_node, value);
                else apply_add(right_node, value);
            }
            left_node >>= 1;
            right_node >>= 1;
        }

        pull_path(original_left, original_right);
    }

    void enable_gcd() {
        // Flush every tag to the leaves, then build GCD data bottom-up once.
        for (int node = 1; node < tree_size; ++node) push_down(node);
        tagged = false;
        gcd_tree.assign(tree.size(), Gcd_node{});
        for (int i = 0; i < n; ++i) {
            Gcd_node& g = gcd_tree[tree_size + i];
            g.first = g.last = tree[tree_size + i].minimum;
        }
        gcd_enabled = true;
        for (int node = tree_size - 1; node >= 1; --node) pull_gcd(node);
    }

    template <bool Minimum>
    int where_extreme(int left, int right) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        prepare_query(left_node, right_node);

        int answer = -1;
        T best{};
        const auto consider = [&](int node) {
            const Node& x = tree[node];
            const T& value = Minimum ? x.minimum : x.maximum;
            const int index = Minimum ? x.min_index : x.max_index;
            if (answer < 0 || (Minimum ? value < best : best < value) ||
                (value == best && index < answer)) {
                answer = index;
                best = value;
            }
        };
        while (left_node < right_node) {
            if (left_node & 1) consider(left_node++);
            if (right_node & 1) consider(--right_node);
            left_node >>= 1;
            right_node >>= 1;
        }
        return answer;
    }

public:
    // What max_right / min_left hand to their predicate: the aggregates of one range.
    struct range_summary {
        T sum{};
        T minimum{};
        T maximum{};
        int length = 0;
    };

private:
    range_summary summary_of(int node) const {
        const Node& x = tree[node];
        return {x.sum, x.minimum, x.maximum, x.length};
    }

    // Length-0 summaries (padding nodes, the empty start) act as the identity.
    static range_summary combine(const range_summary& a, const range_summary& b) {
        if (!a.length) return b;
        if (!b.length) return a;
        return {a.sum + b.sum, std::min(a.minimum, b.minimum), std::max(a.maximum, b.maximum), a.length + b.length};
    }

public:
    Segment_tree() = default;

    explicit Segment_tree(const std::vector<T>& values) {
        init(values);
    }

    void init(const std::vector<T>& values) {
        n = static_cast<int>(values.size());
        tree_size = 1;
        height = 0;
        while (tree_size < n) {
            tree_size <<= 1;
            ++height;
        }
        tagged = false;
        gcd_enabled = false;
        std::vector<Gcd_node>().swap(gcd_tree);

        tree.assign(static_cast<std::size_t>(tree_size) << 1, Node{});
        for (int i = 0; i < n; ++i) {
            Node& x = tree[tree_size + i];
            const T& value = values[static_cast<std::size_t>(i)];
            x.minimum = x.maximum = x.sum = value;
            x.min_index = x.max_index = i;
            x.length = 1;
        }
        for (int node = tree_size - 1; node >= 1; --node) {
            tree[node].length = tree[node << 1].length + tree[node << 1 | 1].length;
            pull_up(node);
        }
    }

    void set(int index, const T& value) {
        point_update<true>(index, value);
    }

    void add(int index, const T& value) {
        point_update<false>(index, value);
    }

    void add(int left, int right, const T& value) {
        range_update<false>(left, right, value);
    }

    void assign(int left, int right, const T& value) {
        range_update<true>(left, right, value);
    }

    T query_min(int left, int right) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        prepare_query(left_node, right_node);
        T result = tree[left_node].minimum;
        while (left_node < right_node) {
            if (left_node & 1) result = std::min(result, tree[left_node++].minimum);
            if (right_node & 1) result = std::min(result, tree[--right_node].minimum);
            left_node >>= 1;
            right_node >>= 1;
        }
        return result;
    }

    T query_max(int left, int right) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        prepare_query(left_node, right_node);
        T result = tree[left_node].maximum;
        while (left_node < right_node) {
            if (left_node & 1) result = std::max(result, tree[left_node++].maximum);
            if (right_node & 1) result = std::max(result, tree[--right_node].maximum);
            left_node >>= 1;
            right_node >>= 1;
        }
        return result;
    }

    int where_min(int left, int right) {
        return where_extreme<true>(left, right);
    }

    int where_max(int left, int right) {
        return where_extreme<false>(left, right);
    }

    T query_sum(int left, int right) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        prepare_query(left_node, right_node);
        T result{};
        while (left_node < right_node) {
            if (left_node & 1) result += tree[left_node++].sum;
            if (right_node & 1) result += tree[--right_node].sum;
            left_node >>= 1;
            right_node >>= 1;
        }
        return result;
    }

    T query_gcd(int left, int right) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        if (!gcd_enabled) enable_gcd();
        int left_node = left + tree_size;
        int right_node = right + 1 + tree_size;
        prepare_query(left_node, right_node);
        // The GCD of a range is the GCD of its covering nodes' GCDs; order does not matter.
        T result{};
        const auto take = [&](int node) {
            const Gcd_node& g = gcd_tree[node];
            result = gcd(result, g.diff_gcd);
            if (result != T(1)) result = gcd(result, g.first);
        };
        while (left_node < right_node) {
            if (left_node & 1) take(left_node++);
            if (right_node & 1) take(--right_node);
            if (result == T(1)) return result;
            left_node >>= 1;
            right_node >>= 1;
        }
        return result;
    }

    T get(int index) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        const int node = index + tree_size;
        if (tagged) push_paths(node, node);
        return tree[node].minimum;
    }

    // Largest r such that pred(summary of [left, r]) is true, scanning right from left;
    // left - 1 if it already fails at left. pred must be monotone (true, ..., true, false, ...).
    // Example: first index where the prefix sum from left reaches k is max_right(left, s.sum < k) + 1.
    template <class F>
    int max_right(int left, F pred) {
#ifdef ZZ_LIBRARY_DEBUG
        if (left < 0 || left > n) throw std::out_of_range("zzlib::Segment_tree< T, zkw >::max_right: invalid left");
#endif
        if (left == n) return n - 1;
        int p = left + tree_size;
        if (tagged) push_paths(p, p);
        range_summary acc;
        do {
            while (!(p & 1)) p >>= 1;
            range_summary next = combine(acc, summary_of(p));
            if (!pred(next)) {
                while (p < tree_size) {
                    push_down(p);
                    p <<= 1;
                    next = combine(acc, summary_of(p));
                    if (pred(next)) {
                        acc = next;
                        ++p;
                    }
                }
                return p - tree_size - 1;
            }
            acc = next;
            ++p;
        } while ((p & -p) != p);
        return n - 1;
    }

    // Smallest l such that pred(summary of [l, right]) is true, scanning left from right;
    // right + 1 if it already fails at right. pred must be monotone.
    template <class F>
    int min_left(int right, F pred) {
#ifdef ZZ_LIBRARY_DEBUG
        if (right < -1 || right >= n) throw std::out_of_range("zzlib::Segment_tree< T, zkw >::min_left: invalid right");
#endif
        if (right == -1) return 0;
        int p = right + 1 + tree_size;
        if (tagged) push_paths(p - 1, p - 1);
        range_summary acc;
        do {
            --p;
            while (p > 1 && (p & 1)) p >>= 1;
            range_summary next = combine(summary_of(p), acc);
            if (!pred(next)) {
                while (p < tree_size) {
                    push_down(p);
                    p = p << 1 | 1;
                    next = combine(summary_of(p), acc);
                    if (pred(next)) {
                        acc = next;
                        --p;
                    }
                }
                return p + 1 - tree_size;
            }
            acc = next;
        } while ((p & -p) != p);
        return 0;
    }

    int size() const {
        return n;
    }

    bool empty() const {
        return n == 0;
    }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_SEG_TREE_ZKW_HPP
