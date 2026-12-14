#ifndef ZZ_LIBRARY_SEG_TREE_LAZY_HPP
#define ZZ_LIBRARY_SEG_TREE_LAZY_HPP

#include "core.hpp"

namespace zzlib {

template <class T>
class Segment_tree<T, lazy> {
private:
    static constexpr int domain_left = 0;
    static constexpr int domain_right = 1'000'000'000;

    // 64 bytes for T = long long: one cache line per node.
    struct Node {
        T minimum{};
        T maximum{};
        T sum{};
        T add_tag{};
        T assign_tag{};
        int left = 0;
        int right = 0;
        int min_index = 0;
        int max_index = 0;
        bool has_assign = false;
    };

    // GCD data lives beside the nodes (same index) and exists only after the first
    // query_gcd. gcd(values[l..r]) = gcd(first, gcd of adjacent differences).
    struct Gcd_node {
        T first{};
        T last{};
        T diff_gcd{};
    };

    // What one query needs. Each query kind fills and merges only its own fields,
    // so query_sum never touches GCDs or extremum positions.
    enum Kind { SUM, MIN, MAX, GCD };

    struct Info {
        T value{};       // sum, minimum or maximum; first value for GCD
        T last{};        // GCD only
        T diff_gcd{};    // GCD only
        int index = 0;   // MIN / MAX: leftmost position of the extremum
    };

    // Mutable because query_gcd (a const query) builds GCD data on first use.
    std::vector<Node> nodes{Node{}};
    mutable std::vector<Gcd_node> gcd_nodes;
    std::vector<int> free_nodes;
    int root = 0;
    // GCD fields are maintained only after the first query_gcd, so other workloads
    // skip two GCDs on every pull.
    mutable bool gcd_enabled = false;

    static T absolute(T value) {
        return value < T() ? -value : value;
    }

    static T gcd(const T& left, const T& right) {
        return detail::seg_gcd(left, right);
    }

    static T diff_gcd_of(const Gcd_node& lhs, const Gcd_node& rhs) {
        // A GCD of 1 cannot shrink further, so skip the second call then.
        T result = gcd(lhs.diff_gcd, rhs.diff_gcd);
        if (result != T(1)) result = gcd(result, lhs.last - rhs.first);
        return result;
    }

    // Build GCD data bottom-up. A childless node is one uniform value; a node with
    // children sees them shifted by its own pending add (an assigned node has none).
    void rebuild_gcd(int index) const {
        const Node& node = nodes[static_cast<std::size_t>(index)];
        Gcd_node& g = gcd_nodes[static_cast<std::size_t>(index)];
        if (!node.left && !node.right) {
            g = {node.minimum, node.minimum, T()};
            return;
        }
        if (node.left) rebuild_gcd(node.left);
        if (node.right) rebuild_gcd(node.right);
        const Gcd_node& a = gcd_nodes[static_cast<std::size_t>(node.left)];
        const Gcd_node& b = gcd_nodes[static_cast<std::size_t>(node.right)];
        g = {a.first + node.add_tag, b.last + node.add_tag, diff_gcd_of(a, b)};
    }

    void enable_gcd() const {
        if (gcd_enabled) return;
        gcd_nodes.assign(nodes.size(), Gcd_node{});
        if (root) rebuild_gcd(root);
        gcd_enabled = true;
    }

    static int midpoint(int left, int right) {
        return left + (right - left) / 2;
    }

    static T sum_for(const T& value, int left, int right) {
        return value * static_cast<std::int64_t>(right - left + 1);
    }

#ifdef ZZ_LIBRARY_DEBUG
    static void check_range(int left, int right) {
        if (left < domain_left || right > domain_right || left > right) {
            throw std::out_of_range("zzlib::Segment_tree< T, lazy >: invalid range");
        }
    }

    static void check_index(int index) {
        if (index < domain_left || index > domain_right) {
            throw std::out_of_range("zzlib::Segment_tree< T, lazy >: index out of range");
        }
    }
#endif

    int allocate_node() {
        if (free_nodes.empty()) {
            nodes.emplace_back();
            if (gcd_enabled) gcd_nodes.emplace_back();
            return static_cast<int>(nodes.size() - 1);
        }
        const int index = free_nodes.back();
        free_nodes.pop_back();
        nodes[static_cast<std::size_t>(index)] = Node{};
        if (gcd_enabled) gcd_nodes[static_cast<std::size_t>(index)] = Gcd_node{};
        return index;
    }

    void release_subtree(int index) {
        if (!index) return;
        const int left = nodes[static_cast<std::size_t>(index)].left;
        const int right = nodes[static_cast<std::size_t>(index)].right;
        release_subtree(left);
        release_subtree(right);
        nodes[static_cast<std::size_t>(index)] = Node{};
        free_nodes.push_back(index);
    }

    void apply_assign(int index, int left, int right, const T& value) {
        const int old_left = nodes[static_cast<std::size_t>(index)].left;
        const int old_right = nodes[static_cast<std::size_t>(index)].right;
        release_subtree(old_left);
        release_subtree(old_right);

        Node& node = nodes[static_cast<std::size_t>(index)];
        node.minimum = value;
        node.maximum = value;
        node.sum = sum_for(value, left, right);
        if (gcd_enabled) gcd_nodes[static_cast<std::size_t>(index)] = {value, value, T()};
        node.left = 0;
        node.right = 0;
        node.min_index = left;
        node.max_index = left;
        node.add_tag = T();
        node.assign_tag = value;
        node.has_assign = true;
    }

    void apply_add(int index, int left, int right, const T& value) {
        Node& node = nodes[static_cast<std::size_t>(index)];
        node.minimum += value;
        node.maximum += value;
        node.sum += sum_for(value, left, right);
        if (gcd_enabled) {
            Gcd_node& g = gcd_nodes[static_cast<std::size_t>(index)];
            g.first += value;
            g.last += value;
        }
        if (!node.left && !node.right) {
            node.min_index = left;
            node.max_index = left;
        }
        if (node.has_assign) node.assign_tag += value;
        else node.add_tag += value;
    }

    void push(int index, int left, int right) {
        if (left == right) return;
        int child_left = nodes[static_cast<std::size_t>(index)].left;
        int child_right = nodes[static_cast<std::size_t>(index)].right;
        const int middle = midpoint(left, right);

        if (nodes[static_cast<std::size_t>(index)].has_assign) {
            const T value = nodes[static_cast<std::size_t>(index)].assign_tag;
            if (!child_left) child_left = allocate_node();
            if (!child_right) child_right = allocate_node();
            apply_assign(child_left, left, middle, value);
            apply_assign(child_right, middle + 1, right, value);
            nodes[static_cast<std::size_t>(index)].has_assign = false;
            nodes[static_cast<std::size_t>(index)].assign_tag = T();
        }

        const T add_value = nodes[static_cast<std::size_t>(index)].add_tag;
        if (add_value != T()) {
            if (!child_left) child_left = allocate_node();
            if (!child_right) child_right = allocate_node();
            apply_add(child_left, left, middle, add_value);
            apply_add(child_right, middle + 1, right, add_value);
            nodes[static_cast<std::size_t>(index)].add_tag = T();
        }

        nodes[static_cast<std::size_t>(index)].left = child_left;
        nodes[static_cast<std::size_t>(index)].right = child_right;
    }

    void pull(int index, int left, int right) {
        const int child_left = nodes[static_cast<std::size_t>(index)].left;
        const int child_right = nodes[static_cast<std::size_t>(index)].right;
        const Node& lhs = nodes[static_cast<std::size_t>(child_left)];
        const Node& rhs = nodes[static_cast<std::size_t>(child_right)];
        const int middle = midpoint(left, right);

        Node& node = nodes[static_cast<std::size_t>(index)];
        node.sum = lhs.sum + rhs.sum;
        if (gcd_enabled) {
            const Gcd_node& a = gcd_nodes[static_cast<std::size_t>(child_left)];
            const Gcd_node& b = gcd_nodes[static_cast<std::size_t>(child_right)];
            gcd_nodes[static_cast<std::size_t>(index)] = {a.first, b.last, diff_gcd_of(a, b)};
        }

        const T left_min = child_left ? lhs.minimum : T();
        const T right_min = child_right ? rhs.minimum : T();
        const T left_max = child_left ? lhs.maximum : T();
        const T right_max = child_right ? rhs.maximum : T();
        const int left_min_index = child_left ? lhs.min_index : left;
        const int right_min_index = child_right ? rhs.min_index : middle + 1;
        const int left_max_index = child_left ? lhs.max_index : left;
        const int right_max_index = child_right ? rhs.max_index : middle + 1;

        if (left_min <= right_min) {
            node.minimum = left_min;
            node.min_index = left_min_index;
        } else {
            node.minimum = right_min;
            node.min_index = right_min_index;
        }
        if (left_max >= right_max) {
            node.maximum = left_max;
            node.max_index = left_max_index;
        } else {
            node.maximum = right_max;
            node.max_index = right_max_index;
        }
    }

    bool can_remove(int index) const {
        const Node& node = nodes[static_cast<std::size_t>(index)];
        return !node.left && !node.right && !node.has_assign && node.add_tag == T() &&
               node.minimum == T() && node.maximum == T();
    }

    int update_add(int index, int left, int right,
                   int query_left, int query_right, const T& value) {
        if (value == T()) return index;
        if (!index) index = allocate_node();
        if (query_left <= left && right <= query_right) {
            apply_add(index, left, right, value);
            return index;
        }

        push(index, left, right);
        const int middle = midpoint(left, right);
        if (query_left <= middle) {
            const int child = update_add(nodes[static_cast<std::size_t>(index)].left, left, middle, query_left, query_right, value);
            nodes[static_cast<std::size_t>(index)].left = child;
        }
        if (query_right > middle) {
            const int child = update_add(nodes[static_cast<std::size_t>(index)].right, middle + 1, right, query_left, query_right, value);
            nodes[static_cast<std::size_t>(index)].right = child;
        }
        pull(index, left, right);
        if (can_remove(index)) {
            release_subtree(index);
            return 0;
        }
        return index;
    }

    int update_assign(int index, int left, int right, int query_left, int query_right, const T& value) {
        if (query_left <= left && right <= query_right) {
            if (value == T()) {
                release_subtree(index);
                return 0;
            }
            if (!index) index = allocate_node();
            apply_assign(index, left, right, value);
            return index;
        }
        if (!index && value == T()) return 0;
        if (!index) index = allocate_node();

        push(index, left, right);
        const int middle = midpoint(left, right);
        if (query_left <= middle) {
            const int child = update_assign(nodes[static_cast<std::size_t>(index)].left, left, middle, query_left, query_right, value);
            nodes[static_cast<std::size_t>(index)].left = child;
        }
        if (query_right > middle) {
            const int child = update_assign(nodes[static_cast<std::size_t>(index)].right, middle + 1, right, query_left, query_right, value);
            nodes[static_cast<std::size_t>(index)].right = child;
        }
        pull(index, left, right);
        if (can_remove(index)) {
            release_subtree(index);
            return 0;
        }
        return index;
    }

    int build(const std::vector<T>& values, int left, int right) {
        if (left >= static_cast<int>(values.size())) return 0;
        if (left == right) {
            const T& value = values[static_cast<std::size_t>(left)];
            if (value == T()) return 0;
            const int index = allocate_node();
            apply_assign(index, left, right, value);
            return index;
        }

        const int middle = midpoint(left, right);
        const int child_left = build(values, left, middle);
        const int child_right = build(values, middle + 1, right);
        if (!child_left && !child_right) return 0;
        const int index = allocate_node();
        nodes[static_cast<std::size_t>(index)].left = child_left;
        nodes[static_cast<std::size_t>(index)].right = child_right;
        pull(index, left, right);
        return index;
    }

    template <Kind K>
    static Info merge(const Info& left, const Info& right) {
        if constexpr (K == SUM) {
            return {left.value + right.value, T(), T(), 0};
        } else if constexpr (K == MIN) {
            return right.value < left.value ? right : left;
        } else if constexpr (K == MAX) {
            return left.value < right.value ? right : left;
        } else {
            Info result{left.value, right.last, gcd(left.diff_gcd, right.diff_gcd), 0};
            if (result.diff_gcd != T(1)) result.diff_gcd = gcd(result.diff_gcd, left.last - right.value);
            return result;
        }
    }

    // A fully covered piece [left, right] seen through the ancestors' pending tags.
    template <Kind K>
    Info covered(int index, int left, int right, bool carry_assign, const T& carry_assign_value, const T& carry_add) const {
        if (carry_assign) {
            if constexpr (K == SUM) return {sum_for(carry_assign_value, left, right), T(), T(), 0};
            else if constexpr (K == GCD) return {carry_assign_value, carry_assign_value, T(), 0};
            else return {carry_assign_value, T(), T(), left};
        }
        if (!index) {
            if constexpr (K == SUM) return {sum_for(carry_add, left, right), T(), T(), 0};
            else if constexpr (K == GCD) return {carry_add, carry_add, T(), 0};
            else return {carry_add, T(), T(), left};
        }
        const Node& node = nodes[static_cast<std::size_t>(index)];
        if constexpr (K == SUM) return {node.sum + sum_for(carry_add, left, right), T(), T(), 0};
        else if constexpr (K == MIN) return {node.minimum + carry_add, T(), T(), node.min_index};
        else if constexpr (K == MAX) return {node.maximum + carry_add, T(), T(), node.max_index};
        else {
            const Gcd_node& g = gcd_nodes[static_cast<std::size_t>(index)];
            return {g.first + carry_add, g.last + carry_add, g.diff_gcd, 0};
        }
    }

    template <Kind K>
    Info query_rec(int index, int left, int right, int query_left, int query_right, bool carry_assign, const T& carry_assign_value, const T& carry_add) const {
        if (query_left <= left && right <= query_right) {
            return covered<K>(index, left, right, carry_assign, carry_assign_value, carry_add);
        }

        // Queries carry pending ancestor tags without pushing or allocating nodes.
        bool next_assign = carry_assign;
        T next_assign_value = carry_assign_value;
        T next_add = carry_add;
        int child_left = 0, child_right = 0;
        if (!carry_assign && index) {
            const Node& node = nodes[static_cast<std::size_t>(index)];
            if (node.has_assign) {
                next_assign = true;
                next_assign_value = node.assign_tag + carry_add;
                next_add = T();
            } else {
                next_add = node.add_tag + carry_add;
                child_left = node.left;
                child_right = node.right;
            }
        }

        const int middle = midpoint(left, right);
        if (query_right <= middle) {
            return query_rec<K>(child_left, left, middle, query_left, query_right, next_assign, next_assign_value, next_add);
        }
        if (query_left > middle) {
            return query_rec<K>(child_right, middle + 1, right, query_left, query_right, next_assign, next_assign_value, next_add);
        }
        return merge<K>(query_rec<K>(child_left, left, middle, query_left, query_right, next_assign, next_assign_value, next_add),
                        query_rec<K>(child_right, middle + 1, right, query_left, query_right, next_assign, next_assign_value, next_add));
    }

    template <Kind K>
    Info query_info(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return query_rec<K>(root, domain_left, domain_right, left, right, false, T(), T());
    }

public:
    Segment_tree() = default;

    explicit Segment_tree(const std::vector<T>& values) {
        init(values);
    }

    void init(const std::vector<T>& values) {
#ifdef ZZ_LIBRARY_DEBUG
        if (values.size() > static_cast<std::size_t>(domain_right + 1)) {
            throw std::length_error("zzlib::Segment_tree< T, lazy >: initial vector exceeds domain");
        }
#endif
        std::vector<Node>().swap(nodes);
        nodes.emplace_back();
        std::vector<int>().swap(free_nodes);
        std::vector<Gcd_node>().swap(gcd_nodes);
        gcd_enabled = false;
        root = values.empty() ? 0 : build(values, domain_left, domain_right);
    }

    void set(int index, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        root = update_assign(root, domain_left, domain_right, index, index, value);
    }

    void add(int index, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        root = update_add(root, domain_left, domain_right, index, index, value);
    }

    void add(int left, int right, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        root = update_add(root, domain_left, domain_right, left, right, value);
    }

    void assign(int left, int right, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        root = update_assign(root, domain_left, domain_right, left, right, value);
    }

    T query_min(int left, int right) const {
        return query_info<MIN>(left, right).value;
    }

    T query_max(int left, int right) const {
        return query_info<MAX>(left, right).value;
    }

    int where_min(int left, int right) const {
        return query_info<MIN>(left, right).index;
    }

    int where_max(int left, int right) const {
        return query_info<MAX>(left, right).index;
    }

    T query_sum(int left, int right) const {
        return query_info<SUM>(left, right).value;
    }

    T query_gcd(int left, int right) const {
        enable_gcd();
        const Info info = query_info<GCD>(left, right);
        return gcd(info.value, info.diff_gcd);
    }

    // Current value at index.
    T get(int index) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        return query_info<SUM>(index, index).value;
    }

    int size() const {
        return domain_right - domain_left + 1;
    }

    bool empty() const {
        return false;
    }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_SEG_TREE_LAZY_HPP
