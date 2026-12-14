#ifndef ZZ_LIBRARY_FENWICK_HPP
#define ZZ_LIBRARY_FENWICK_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

template <class T>
class fenwick_tree {
private:
    // bit1 and bit2 interleaved: every step of a walk reads both from one cache line.
    struct Node {
        T d{};   // difference array a[i] - a[i - 1]
        T dk{};  // (i - 1) * difference
    };

    int n = 0;
    std::vector<Node> bit;

#ifdef ZZ_LIBRARY_DEBUG
    void check_index(int index) const {
        if (index < 0 || index >= n) {
            throw std::out_of_range("zzlib::Fenwick_tree: index out of range");
        }
    }

    void check_range(int left, int right) const {
        if (left < 0 || right >= n || left > right) {
            throw std::out_of_range("zzlib::Fenwick_tree: invalid range");
        }
    }
#endif

    void add_to_bit(int index, const T& d, const T& dk) {
        for (; index <= n; index += index & -index) {
            Node& x = bit[static_cast<std::size_t>(index)];
            x.d += d;
            x.dk += dk;
        }
    }

    // Difference Fenwick trees: prefix_sum(k) = k * sum(d, k) - sum(dk, k).
    T prefix_sum(int count) const {
        T d{}, dk{};
        for (int index = count; index > 0; index -= index & -index) {
            const Node& x = bit[static_cast<std::size_t>(index)];
            d += x.d;
            dk += x.dk;
        }
        return T(count) * d - dk;
    }

    // a[index] is the prefix sum of the difference array alone: one walk, one array.
    T point_value(int index) const {
        T d{};
        for (++index; index > 0; index -= index & -index) {
            d += bit[static_cast<std::size_t>(index)].d;
        }
        return d;
    }

    void add_range(int left, int right, const T& value) {
        add_to_bit(left + 1, value, value * T(left));
        const int after = right + 2;
        if (after <= n) add_to_bit(after, -value, -value * T(right + 1));
    }

public:
    fenwick_tree() = default;

    explicit fenwick_tree(int count) {
        init(count);
    }

    explicit fenwick_tree(const std::vector<T>& values) {
        init(values);
    }

    // count zeros.
    void init(int count) {
        init(std::vector<T>(static_cast<std::size_t>(count < 0 ? 0 : count)));
    }

    void init(const std::vector<T>& values) {
        n = static_cast<int>(values.size());
        bit.assign(static_cast<std::size_t>(n) + 1, Node{});

        for (int index = 1; index <= n; ++index) {
            Node& x = bit[static_cast<std::size_t>(index)];
            const T difference = values[static_cast<std::size_t>(index - 1)] - (index == 1 ? T() : values[static_cast<std::size_t>(index - 2)]);
            x.d += difference;
            x.dk += difference * T(index - 1);

            const int parent = index + (index & -index);
            if (parent <= n) {
                Node& p = bit[static_cast<std::size_t>(parent)];
                p.d += x.d;
                p.dk += x.dk;
            }
        }
    }

    void set(int index, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        add_range(index, index, value - point_value(index));
    }

    void add(int index, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        add_range(index, index, value);
    }

    void add(int left, int right, const T& value) {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        add_range(left, right, value);
    }

    // Current value of a[index]. O(log n), a single walk.
    T get(int index) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_index(index);
#endif
        return point_value(index);
    }

    // Sum of a[0..index] (closed); index = -1 gives 0.
    T prefix(int index) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (index < -1 || index >= n) throw std::out_of_range("zzlib::Fenwick_tree: invalid prefix index");
#endif
        return prefix_sum(index + 1);
    }

    T query(int left, int right) const {
#ifdef ZZ_LIBRARY_DEBUG
        check_range(left, right);
#endif
        return prefix_sum(right + 1) - prefix_sum(left);
    }

    // Smallest index i with sum of [0, i] >= target, or size() if the total is smaller.
    // Requires every value to be non-negative (prefix sums must not decrease). O(log n).
    int lower_bound(const T& target) const {
        int position = 0;
        T sum1{}, sum2{};
        int step = 1;
        while (step <= n / 2) step <<= 1;
        for (; n > 0 && step > 0; step >>= 1) {
            const int next = position + step;
            if (next > n) continue;
            const Node& x = bit[static_cast<std::size_t>(next)];
            const T candidate1 = sum1 + x.d;
            const T candidate2 = sum2 + x.dk;
            if (T(next) * candidate1 - candidate2 < target) {
                position = next;
                sum1 = candidate1;
                sum2 = candidate2;
            }
        }
        return position;
    }

    int size() const {
        return n;
    }

    bool empty() const {
        return n == 0;
    }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_FENWICK_HPP
