#ifndef ZZ_LIBRARY_SEG_TREE_WAVELET_HPP
#define ZZ_LIBRARY_SEG_TREE_WAVELET_HPP

#include "core.hpp"

namespace zzlib {

namespace detail {

// Wavelet matrix over ranks in [0, sigma): one bit vector per bit of the rank,
// top bit first. Queries take half-open position ranges [left, right).
struct wavelet_levels {
    struct Block {
        std::uint64_t bits = 0;
        int ones_before = 0;
    };

    int n = 0;
    int sigma = 0;
    int levels = 0;
    std::vector<std::vector<Block>> bit_levels;
    std::vector<int> zero_count;

    // ranks is consumed: on return it holds the order after the last level.
    // If arrangement is given, arrangement(d, order) is called with the order that
    // enters level d + 1 (that is, after level d's stable partition).
    template <class Visit>
    void build(std::vector<int> ranks, int sigma_, Visit&& arrangement) {
        n = static_cast<int>(ranks.size());
        sigma = sigma_;
        levels = 1;
        while ((1 << levels) < sigma) ++levels;
        std::vector<int> next(static_cast<std::size_t>(n));
        const std::size_t blocks = static_cast<std::size_t>(n >> 6) + 1;
        bit_levels.assign(static_cast<std::size_t>(levels), std::vector<Block>(blocks));
        zero_count.assign(static_cast<std::size_t>(levels), 0);
        for (int d = 0; d < levels; ++d) {
            const int shift = levels - 1 - d;
            std::vector<Block>& level = bit_levels[static_cast<std::size_t>(d)];
            for (int i = 0; i < n; ++i) {
                if ((ranks[static_cast<std::size_t>(i)] >> shift) & 1) level[static_cast<std::size_t>(i >> 6)].bits |= std::uint64_t(1) << (i & 63);
            }
            int ones = 0;
            for (Block& b : level) {
                b.ones_before = ones;
                ones += __builtin_popcountll(b.bits);
            }
            zero_count[static_cast<std::size_t>(d)] = n - ones;
            int zero_at = 0, one_at = n - ones;
            for (int i = 0; i < n; ++i) {
                const int v = ranks[static_cast<std::size_t>(i)];
                if ((v >> shift) & 1) next[static_cast<std::size_t>(one_at++)] = v;
                else next[static_cast<std::size_t>(zero_at++)] = v;
            }
            ranks.swap(next);
            arrangement(d, ranks);
        }
    }

    void build(std::vector<int> ranks, int sigma_) {
        build(std::move(ranks), sigma_, [](int, const std::vector<int>&) {});
    }

    int rank1(int d, int i) const {
        const Block& b = bit_levels[static_cast<std::size_t>(d)][static_cast<std::size_t>(i >> 6)];
        const int offset = i & 63;
        return b.ones_before + (offset ? __builtin_popcountll(b.bits << (64 - offset)) : 0);
    }

    int rank0(int d, int i) const {
        return i - rank1(d, i);
    }

    // Move [left, right) at level d to its zero / one part on level d + 1.
    // l0 and r0 are rank0(d, left) and rank0(d, right).
    void go_one(int d, int& left, int& right, int l0, int r0) const {
        left = zero_count[static_cast<std::size_t>(d)] + (left - l0);
        right = zero_count[static_cast<std::size_t>(d)] + (right - r0);
    }

    // 0-based k-th smallest rank in [left, right).
    int kth_rank(int left, int right, int k) const {
        int result = 0;
        for (int d = 0; d < levels; ++d) {
            const int l0 = rank0(d, left), r0 = rank0(d, right);
            result <<= 1;
            if (k < r0 - l0) {
                left = l0;
                right = r0;
            } else {
                k -= r0 - l0;
                result |= 1;
                go_one(d, left, right, l0, r0);
            }
        }
        return result;
    }

    // Number of positions in [left, right) with rank < bound.
    int count_less(int left, int right, int bound) const {
        if (bound <= 0) return 0;
        if (bound >= sigma) return right - left;
        int result = 0;
        for (int d = 0; d < levels; ++d) {
            const int l0 = rank0(d, left), r0 = rank0(d, right);
            if ((bound >> (levels - 1 - d)) & 1) {
                result += r0 - l0;
                go_one(d, left, right, l0, r0);
            } else {
                left = l0;
                right = r0;
            }
        }
        return result;
    }
};

} // namespace detail

// Static order statistics. Values are compressed to ranks and stored in a wavelet
// matrix, so k-th and count queries read O(log sigma) cache-friendly words.
// Extra structures (range sums by value, distinct counts, mex) are built on the
// first call that needs them, so code that never asks for them does not pay.
template <class T>
class Segment_tree<T, wavelet> {
private:
    int n = 0;
    std::vector<T> sorted_values;   // distinct values; rank = index here
    std::vector<int> ranks;         // rank of each input position
    detail::wavelet_levels tree;
    std::vector<T> prefix_sum;

    // sum_of_*: value_sums[d * (n + 1) + i] is the sum of the first i values in the
    // order that enters level d + 1.
    mutable std::vector<T> value_sums;

    // distinct: a wavelet over previous-occurrence index + 1.
    mutable detail::wavelet_levels previous_tree;
    mutable bool previous_built = false;

    // mex: persistent tree over values [0, n]; mex_roots[r] holds, for each value,
    // the last position <= r - 1 where it occurs.
    struct Mex_node {
        int left_child = 0;
        int right_child = 0;
        int minimum_last_position = -1;
    };
    mutable std::vector<Mex_node> mex_nodes;
    mutable std::vector<int> mex_roots;

#ifdef ZZ_LIBRARY_DEBUG
    void check_range(int left, int right) const {
        if (left < 0 || right >= n || left > right) {
            throw std::out_of_range("zzlib::Segment_tree< T, wavelet >: invalid range");
        }
    }

    void check_order(int order, int lowest, int length) const {
        if (order < lowest || order > length) {
            throw std::out_of_range("zzlib::Segment_tree< T, wavelet >: k out of range");
        }
    }
#endif

    int rank_lower_bound(const T& value) const {
        return static_cast<int>(std::lower_bound(sorted_values.begin(), sorted_values.end(), value) - sorted_values.begin());
    }

    int rank_upper_bound(const T& value) const {
        return static_cast<int>(std::upper_bound(sorted_values.begin(), sorted_values.end(), value) - sorted_values.begin());
    }

    const T& value_of(int rank) const {
        return sorted_values[static_cast<std::size_t>(rank)];
    }

    // 1-based k-th smallest in the closed range [left, right].
    T kmin(int left, int right, int order) const {
        return value_of(tree.kth_rank(left, right + 1, order - 1));
    }

    int count_below(int left, int right, const T& value) const {
        return tree.count_less(left, right + 1, rank_lower_bound(value));
    }

    void build_value_sums() const {
        if (!value_sums.empty() || n == 0) return;
        const std::size_t row = static_cast<std::size_t>(n) + 1;
        value_sums.assign(row * static_cast<std::size_t>(tree.levels), T());
        detail::wavelet_levels scratch;
        scratch.build(ranks, tree.sigma, [&](int d, const std::vector<int>& order) {
            T* sums = value_sums.data() + row * static_cast<std::size_t>(d);
            for (int i = 0; i < n; ++i) sums[i + 1] = sums[i] + value_of(order[static_cast<std::size_t>(i)]);
        });
    }

    // Sum of positions [left, right) in the order that enters level d + 1.
    T level_sum(int d, int left, int right) const {
        const T* sums = value_sums.data() + (static_cast<std::size_t>(n) + 1) * static_cast<std::size_t>(d);
        return sums[right] - sums[left];
    }

    void build_previous() const {
        if (previous_built) return;
        previous_built = true;
        std::vector<int> last(sorted_values.size(), -1), previous(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            int& seen = last[static_cast<std::size_t>(ranks[static_cast<std::size_t>(i)])];
            previous[static_cast<std::size_t>(i)] = seen + 1;  // 0 means no earlier occurrence
            seen = i;
        }
        previous_tree.build(std::move(previous), n + 1);
    }

    // Value as a mex candidate in [0, n], or -1 when it cannot affect the mex.
    int mex_candidate(const T& v) const {
        if (v < T(0) || T(n) < v) return -1;
        const std::int64_t whole = static_cast<std::int64_t>(v);
        if constexpr (std::is_floating_point_v<T>) {
            if (T(whole) != v) return -1;
        }
        return static_cast<int>(whole);
    }

    int mex_insert(int old_root, int left, int right, int value, int position) const {
        const int node = static_cast<int>(mex_nodes.size());
        mex_nodes.push_back(mex_nodes[static_cast<std::size_t>(old_root)]);
        if (left == right) {
            mex_nodes[static_cast<std::size_t>(node)].minimum_last_position = position;
            return node;
        }
        const int middle = left + (right - left) / 2;
        if (value <= middle) {
            const int child = mex_insert(mex_nodes[static_cast<std::size_t>(node)].left_child, left, middle, value, position);
            mex_nodes[static_cast<std::size_t>(node)].left_child = child;
        } else {
            const int child = mex_insert(mex_nodes[static_cast<std::size_t>(node)].right_child, middle + 1, right, value, position);
            mex_nodes[static_cast<std::size_t>(node)].right_child = child;
        }
        Mex_node& current = mex_nodes[static_cast<std::size_t>(node)];
        current.minimum_last_position = std::min(mex_nodes[static_cast<std::size_t>(current.left_child)].minimum_last_position,
                                                 mex_nodes[static_cast<std::size_t>(current.right_child)].minimum_last_position);
        return node;
    }

    void build_mex() const {
        if (!mex_roots.empty()) return;
        std::size_t depth = 1;
        while ((std::size_t(1) << (depth - 1)) < static_cast<std::size_t>(n) + 1) ++depth;
        mex_nodes.reserve(1 + static_cast<std::size_t>(n) * depth);
        mex_nodes.push_back(Mex_node{});  // node 0: an untouched subtree, every value missing
        mex_roots.reserve(static_cast<std::size_t>(n) + 1);
        mex_roots.push_back(0);
        // A value is a candidate only if some position holds it, so check each rank once.
        std::vector<int> candidate(sorted_values.size());
        for (std::size_t r = 0; r < sorted_values.size(); ++r) candidate[r] = mex_candidate(sorted_values[r]);
        for (int i = 0; i < n; ++i) {
            const int v = candidate[static_cast<std::size_t>(ranks[static_cast<std::size_t>(i)])];
            if (v < 0) mex_roots.push_back(mex_roots.back());
            else mex_roots.push_back(mex_insert(mex_roots.back(), 0, n, v, i));
        }
    }

public:
    Segment_tree() = default;

    explicit Segment_tree(const std::vector<T>& values) {
        init(values);
    }

    void init(const std::vector<T>& values) {
        n = static_cast<int>(values.size());
        sorted_values = values;
        std::sort(sorted_values.begin(), sorted_values.end());
        sorted_values.erase(std::unique(sorted_values.begin(), sorted_values.end()), sorted_values.end());

        ranks.resize(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) ranks[static_cast<std::size_t>(i)] = rank_lower_bound(values[static_cast<std::size_t>(i)]);
        tree.build(ranks, static_cast<int>(sorted_values.size()));

        prefix_sum.assign(static_cast<std::size_t>(n) + 1, T());
        for (int i = 0; i < n; ++i) prefix_sum[static_cast<std::size_t>(i) + 1] = prefix_sum[static_cast<std::size_t>(i)] + values[static_cast<std::size_t>(i)];

        value_sums.clear();
        previous_tree = detail::wavelet_levels{};
        previous_built = false;
        mex_nodes.clear();
        mex_roots.clear();
    }

    int size() const {
        return n;
    }

    bool empty() const {
        return n == 0;
    }

    T query_sum(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return prefix_sum[static_cast<std::size_t>(right) + 1] - prefix_sum[static_cast<std::size_t>(left)];
    }

    T query_min(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return kmin(left, right, 1);
    }

    T query_max(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return kmin(left, right, right - left + 1);
    }

    T find_kmin(int left, int right, int order) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
        check_order(order, 1, right - left + 1);
#endif
        return kmin(left, right, order);
    }

    T find_kmax(int left, int right, int order) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
        check_order(order, 1, right - left + 1);
#endif
        return kmin(left, right, right - left + 2 - order);
    }

    // Median; for an even length, integers give the smaller middle value and
    // floating-point types give the mean of the two middle values.
    T median(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        const int length = right - left + 1;
        if constexpr (std::is_floating_point_v<T>) {
            if (length % 2 == 0) return (kmin(left, right, length / 2) + kmin(left, right, length / 2 + 1)) / T(2);
        }
        return kmin(left, right, (length + 1) / 2);
    }

    // Number of values v in positions [left, right] with lower_value <= v <= upper_value.
    int count(int left, int right, const T& lower_value, const T& upper_value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        if (upper_value < lower_value) return 0;
        return tree.count_less(left, right + 1, rank_upper_bound(upper_value)) -
               tree.count_less(left, right + 1, rank_lower_bound(lower_value));
    }

    // Number of values < value / > value / == value in positions [left, right].
    int count_less(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return count_below(left, right, value);
    }

    int count_greater(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return right - left + 1 - tree.count_less(left, right + 1, rank_upper_bound(value));
    }

    int count_equal(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        const int rank = rank_lower_bound(value);
        if (rank == static_cast<int>(sorted_values.size()) || value < value_of(rank)) return 0;
        return tree.count_less(left, right + 1, rank + 1) - tree.count_less(left, right + 1, rank);
    }

    // Number of distinct values in positions [left, right]. The first call builds
    // a second wavelet matrix in O(n log n).
    int distinct(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        build_previous();
        // Count positions whose previous occurrence is before left (stored as index + 1).
        return previous_tree.count_less(left, right + 1, left + 1);
    }

    // Largest value < value / smallest value >= value in positions [left, right].
    std::optional<T> prev_value(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        const int below = count_below(left, right, value);
        if (below == 0) return std::nullopt;
        return value_of(tree.kth_rank(left, right + 1, below - 1));
    }

    std::optional<T> next_value(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        const int below = count_below(left, right, value);
        if (below == right - left + 1) return std::nullopt;
        return value_of(tree.kth_rank(left, right + 1, below));
    }

    // Sum of the k smallest values in positions [left, right]; 0 <= k <= length.
    // The first call to a sum_of_* method builds O(n log sigma) prefix sums.
    T sum_of_kmin(int left, int right, int order) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
        check_order(order, 0, right - left + 1);
#endif
        if (order == 0) return T();
        build_value_sums();
        int l = left, r = right + 1, rank = 0;
        T result = T();
        for (int d = 0; d < tree.levels; ++d) {
            const int l0 = tree.rank0(d, l), r0 = tree.rank0(d, r);
            rank <<= 1;
            if (order <= r0 - l0) {
                l = l0;
                r = r0;
            } else {
                result += level_sum(d, l0, r0);  // every value in the zero part is taken
                order -= r0 - l0;
                rank |= 1;
                tree.go_one(d, l, r, l0, r0);
            }
        }
        return result + value_of(rank) * static_cast<T>(order);
    }

    // Sum of the values < value in positions [left, right].
    T sum_of_less(int left, int right, const T& value) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        const int bound = rank_lower_bound(value);
        if (bound <= 0) return T();
        if (bound >= tree.sigma) return query_sum(left, right);
        build_value_sums();
        int l = left, r = right + 1;
        T result = T();
        for (int d = 0; d < tree.levels; ++d) {
            const int l0 = tree.rank0(d, l), r0 = tree.rank0(d, r);
            if ((bound >> (tree.levels - 1 - d)) & 1) {
                result += level_sum(d, l0, r0);
                tree.go_one(d, l, r, l0, r0);
            } else {
                l = l0;
                r = r0;
            }
        }
        return result;
    }

    // Smallest non-negative integer missing from positions [left, right]. The first
    // call builds a persistent tree in O(n log n).
    T query_mex(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        build_mex();
        int node = mex_roots[static_cast<std::size_t>(right) + 1];
        int lo = 0, hi = n;
        while (lo < hi) {
            const int middle = lo + (hi - lo) / 2;
            const Mex_node& current = mex_nodes[static_cast<std::size_t>(node)];
            if (mex_nodes[static_cast<std::size_t>(current.left_child)].minimum_last_position < left) {
                node = current.left_child;
                hi = middle;
            } else {
                node = current.right_child;
                lo = middle + 1;
            }
        }
        return static_cast<T>(lo);
    }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_SEG_TREE_WAVELET_HPP
