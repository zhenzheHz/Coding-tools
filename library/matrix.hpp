#ifndef ZZ_LIBRARY_MATRIX_HPP
#define ZZ_LIBRARY_MATRIX_HPP

#include "core/config.hpp"
#include "core/traits.hpp"

namespace zzlib {

// ───────────── semirings ─────────────
// A semiring gives zero() (identity of add, absorbs mul), one() (identity of mul), add and mul.

template<class T>
struct plus_times_semiring {
    static T zero() { return T(0); }
    static T one() { return T(1); }
    static T add(const T& a, const T& b) { return a + b; }
    static T mul(const T& a, const T& b) { return a * b; }
};

// (min, +): entry = shortest length; inf() means "no path".
template<class T>
struct min_plus_semiring {
    static constexpr T inf() { return std::numeric_limits<T>::max(); }
    static T zero() { return inf(); }
    static T one() { return T(0); }
    static T add(const T& a, const T& b) { return b < a ? b : a; }
    static T mul(const T& a, const T& b) { return (a == inf() || b == inf()) ? inf() : a + b; }
};

// (max, +): entry = longest length; neg_inf() means "no path".
template<class T>
struct max_plus_semiring {
    static constexpr T neg_inf() { return std::numeric_limits<T>::lowest(); }
    static T zero() { return neg_inf(); }
    static T one() { return T(0); }
    static T add(const T& a, const T& b) { return a < b ? b : a; }
    static T mul(const T& a, const T& b) { return (a == neg_inf() || b == neg_inf()) ? neg_inf() : a + b; }
};

namespace detail {

[[noreturn]] inline void matrix_fail_shape(const char* what) { throw std::invalid_argument(what); }

} // namespace detail

// ───────────── matrix ─────────────
// Row-major and contiguous. a[i][j] is a row view, so debug(a) and debug2(a) print it directly.

template<class T, class S = plus_times_semiring<T>>
class matrix {
    static constexpr bool is_field_ops = std::is_same_v<S, plus_times_semiring<T>>;
    // Complex<double> counts as floating point: pivot by abs() and compare with eps.
    static constexpr bool is_float = detail::is_floating_like_v<T>;
    static constexpr bool is_integer = detail::is_integer_v<T>;

public:
    using value_type = T;
    using semiring = S;
    using eps_type = std::conditional_t<is_float, detail::real_type_t<T>, double>;

    // Zero test tolerance for floating-point elimination (det, rank, inverse, solve, gauss).
    static inline eps_type eps = eps_type(1e-9);

    template<class P>
    class row_view {
        P p_;
        int n_;

    public:
        row_view(P p, int n) : p_(p), n_(n) {}
        std::remove_pointer_t<P>& operator[](int j) const {
#ifdef ZZ_LIBRARY_DEBUG
            if (j < 0 || j >= n_) throw std::out_of_range("zzlib::matrix: column index out of range");
#endif
            return p_[j];
        }
        int size() const { return n_; }
        P begin() const { return p_; }
        P end() const { return p_ + n_; }
    };

    template<class P>
    class row_iterator {
        P p_;
        int m_, i_;

    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = row_view<P>;
        using difference_type = std::ptrdiff_t;
        using pointer = void;
        using reference = row_view<P>;

        row_iterator(P p, int m, int i) : p_(p), m_(m), i_(i) {}
        row_view<P> operator*() const { return row_view<P>(p_ + static_cast<std::ptrdiff_t>(i_) * m_, m_); }
        row_iterator& operator++() { ++i_; return *this; }
        row_iterator operator++(int) { row_iterator t = *this; ++i_; return t; }
        bool operator==(const row_iterator& o) const { return i_ == o.i_; }
        bool operator!=(const row_iterator& o) const { return i_ != o.i_; }
    };

    struct solution {
        std::vector<T> x;                    // One solution.
        std::vector<std::vector<T>> basis;   // Basis of the null space; every x + sum c_k basis[k] solves it.
    };

    // ---------- construction ----------

    matrix() = default;
    matrix(int n, int m) : matrix(n, m, S::zero()) {}
    matrix(int n, int m, const T& v) : n_(n), m_(m) {
#ifdef ZZ_LIBRARY_DEBUG
        if (n < 0 || m < 0) detail::matrix_fail_shape("zzlib::matrix: negative size");
#endif
        a_.assign(static_cast<std::size_t>(n) * static_cast<std::size_t>(m), v);
    }
    matrix(std::initializer_list<std::initializer_list<T>> rows)
        : n_(static_cast<int>(rows.size())), m_(rows.size() ? static_cast<int>(rows.begin()->size()) : 0) {
        a_.reserve(static_cast<std::size_t>(n_) * static_cast<std::size_t>(m_));
        for (const auto& r : rows) {
            if (static_cast<int>(r.size()) != m_) detail::matrix_fail_shape("zzlib::matrix: rows have different lengths");
            a_.insert(a_.end(), r.begin(), r.end());
        }
    }
    explicit matrix(const std::vector<std::vector<T>>& g)
        : n_(static_cast<int>(g.size())), m_(g.empty() ? 0 : static_cast<int>(g[0].size())) {
        a_.reserve(static_cast<std::size_t>(n_) * static_cast<std::size_t>(m_));
        for (const auto& r : g) {
            if (static_cast<int>(r.size()) != m_) detail::matrix_fail_shape("zzlib::matrix: rows have different lengths");
            a_.insert(a_.end(), r.begin(), r.end());
        }
    }

    static matrix identity(int n) {
        matrix r(n, n);
        for (int i = 0; i < n; ++i) r.row(i)[i] = S::one();
        return r;
    }

    // ---------- access ----------

    int rows() const { return n_; }
    int cols() const { return m_; }
    int size() const { return n_; }

    row_view<T*> operator[](int i) {
        check_row(i);
        return row_view<T*>(row(i), m_);
    }
    row_view<const T*> operator[](int i) const {
        check_row(i);
        return row_view<const T*>(row(i), m_);
    }

    row_iterator<T*> begin() { return row_iterator<T*>(a_.data(), m_, 0); }
    row_iterator<T*> end() { return row_iterator<T*>(a_.data(), m_, n_); }
    row_iterator<const T*> begin() const { return row_iterator<const T*>(a_.data(), m_, 0); }
    row_iterator<const T*> end() const { return row_iterator<const T*>(a_.data(), m_, n_); }

    // ---------- arithmetic ----------

    matrix& operator+=(const matrix& b) {
        same_shape(b, "zzlib::matrix: + needs equal shapes");
        for (std::size_t i = 0; i < a_.size(); ++i) a_[i] = S::add(a_[i], b.a_[i]);
        return *this;
    }
    matrix& operator-=(const matrix& b) {
        static_assert(is_field_ops, "zzlib::matrix: - needs the default (+, *) semiring");
        same_shape(b, "zzlib::matrix: - needs equal shapes");
        for (std::size_t i = 0; i < a_.size(); ++i) a_[i] -= b.a_[i];
        return *this;
    }
    matrix operator-() const {
        static_assert(is_field_ops, "zzlib::matrix: unary - needs the default (+, *) semiring");
        matrix r = *this;
        for (T& x : r.a_) x = -x;
        return r;
    }
    friend matrix operator+(matrix a, const matrix& b) { return a += b; }
    friend matrix operator-(matrix a, const matrix& b) { return a -= b; }

    friend matrix operator*(const matrix& a, const matrix& b) {
#ifdef ZZ_LIBRARY_DEBUG
        if (a.m_ != b.n_) detail::matrix_fail_shape("zzlib::matrix: a * b needs a.cols() == b.rows()");
#endif
        matrix c(a.n_, b.m_);
        const T zero = S::zero();
        for (int i = 0; i < a.n_; ++i) {
            T* ci = c.row(i);
            const T* ai = a.row(i);
            for (int k = 0; k < a.m_; ++k) {
                const T aik = ai[k];
                if (aik == zero) continue;
                const T* bk = b.row(k);
                for (int j = 0; j < b.m_; ++j) ci[j] = S::add(ci[j], S::mul(aik, bk[j]));
            }
        }
        return c;
    }
    matrix& operator*=(const matrix& b) { return *this = *this * b; }

    matrix& operator*=(const T& c) {
        for (T& x : a_) x = S::mul(x, c);
        return *this;
    }
    friend matrix operator*(matrix a, const T& c) { return a *= c; }
    friend matrix operator*(const T& c, matrix a) {
        for (T& x : a.a_) x = S::mul(c, x);
        return a;
    }

    friend std::vector<T> operator*(const matrix& a, const std::vector<T>& v) {
#ifdef ZZ_LIBRARY_DEBUG
        if (static_cast<int>(v.size()) != a.m_) detail::matrix_fail_shape("zzlib::matrix: a * v needs v.size() == a.cols()");
#endif
        std::vector<T> r(static_cast<std::size_t>(a.n_), S::zero());
        for (int i = 0; i < a.n_; ++i) {
            const T* ai = a.row(i);
            T s = S::zero();
            for (int j = 0; j < a.m_; ++j) s = S::add(s, S::mul(ai[j], v[static_cast<std::size_t>(j)]));
            r[static_cast<std::size_t>(i)] = s;
        }
        return r;
    }

    matrix pow(long long e) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (n_ != m_) detail::matrix_fail_shape("zzlib::matrix: pow needs a square matrix");
        if (e < 0) throw std::domain_error("zzlib::matrix: pow needs e >= 0");
#endif
        matrix r = identity(n_), b = *this;
        while (e > 0) {
            if (e & 1) r = r * b;
            e >>= 1;
            if (e) b = b * b;
        }
        return r;
    }

    matrix transpose() const {
        matrix r(m_, n_);
        for (int i = 0; i < n_; ++i)
            for (int j = 0; j < m_; ++j) r.row(j)[i] = row(i)[j];
        return r;
    }

    friend bool operator==(const matrix& a, const matrix& b) { return a.n_ == b.n_ && a.m_ == b.m_ && a.a_ == b.a_; }
    friend bool operator!=(const matrix& a, const matrix& b) { return !(a == b); }

    // ---------- linear algebra ----------
    // det works for integers (exact Bareiss), floating point and field types such as modint.
    // rank / inverse / solve / gauss need division: floating point, modint or a fraction type.

    T det() const {
        static_assert(is_field_ops, "zzlib::matrix: det needs the default (+, *) semiring");
#ifdef ZZ_LIBRARY_DEBUG
        if (n_ != m_) detail::matrix_fail_shape("zzlib::matrix: det needs a square matrix");
#endif
        if constexpr (is_integer) return det_bareiss();
        else {
            matrix a = *this;
            const int n = n_;
            T d = T(1);
            for (int c = 0; c < n; ++c) {
                const int p = a.find_pivot(c, c);
                if (p < 0) return T(0);
                if (p != c) { a.swap_rows(p, c); d = -d; }
                T* rc = a.row(c);
                d *= rc[c];
                const T inv = T(1) / rc[c];
                for (int i = c + 1; i < n; ++i) {
                    T* ri = a.row(i);
                    if (ri[c] == T(0)) continue;
                    const T f = ri[c] * inv;
                    for (int j = c + 1; j < n; ++j) ri[j] -= f * rc[j];
                }
            }
            return d;
        }
    }

    int rank() const {
        matrix a = *this;
        return a.gauss();
    }

    // Reduces *this to reduced row echelon form; returns the rank.
    int gauss() {
        require_field();
        return static_cast<int>(eliminate(m_).size());
    }

    std::optional<matrix> inverse() const {
        require_field();
#ifdef ZZ_LIBRARY_DEBUG
        if (n_ != m_) detail::matrix_fail_shape("zzlib::matrix: inverse needs a square matrix");
#endif
        const int n = n_;
        matrix aug(n, 2 * n);
        for (int i = 0; i < n; ++i) {
            std::copy(row(i), row(i) + n, aug.row(i));
            aug.row(i)[n + i] = T(1);
        }
        if (static_cast<int>(aug.eliminate(n).size()) < n) return std::nullopt;
        matrix r(n, n);
        for (int i = 0; i < n; ++i) std::copy(aug.row(i) + n, aug.row(i) + 2 * n, r.row(i));
        return r;
    }

    // Solves A x = b. Returns nullopt when there is no solution.
    std::optional<solution> solve(const std::vector<T>& b) const {
        require_field();
#ifdef ZZ_LIBRARY_DEBUG
        if (static_cast<int>(b.size()) != n_) detail::matrix_fail_shape("zzlib::matrix: solve needs b.size() == rows()");
#endif
        const int n = n_, m = m_;
        matrix aug(n, m + 1);
        for (int i = 0; i < n; ++i) {
            std::copy(row(i), row(i) + m, aug.row(i));
            aug.row(i)[m] = b[static_cast<std::size_t>(i)];
        }
        const std::vector<int> piv = aug.eliminate(m);
        const int r = static_cast<int>(piv.size());
        for (int i = r; i < n; ++i)
            if (!is_zero(aug.row(i)[m])) return std::nullopt;

        solution s;
        s.x.assign(static_cast<std::size_t>(m), T(0));
        for (int k = 0; k < r; ++k) s.x[static_cast<std::size_t>(piv[k])] = aug.row(k)[m];
        std::vector<char> is_pivot(static_cast<std::size_t>(m), 0);
        for (int c : piv) is_pivot[static_cast<std::size_t>(c)] = 1;
        for (int f = 0; f < m; ++f) {
            if (is_pivot[static_cast<std::size_t>(f)]) continue;
            std::vector<T> v(static_cast<std::size_t>(m), T(0));
            v[static_cast<std::size_t>(f)] = T(1);
            for (int k = 0; k < r; ++k) v[static_cast<std::size_t>(piv[k])] = -aug.row(k)[f];
            s.basis.push_back(std::move(v));
        }
        return s;
    }

    // ---------- I/O ----------
    // << prints one row per line, values separated by spaces, no trailing newline.
    // >> reads rows() * cols() values into a matrix that already has its size.

    friend std::ostream& operator<<(std::ostream& os, const matrix& a) {
        for (int i = 0; i < a.n_; ++i) {
            if (i) os << '\n';
            for (int j = 0; j < a.m_; ++j) {
                if (j) os << ' ';
                os << a.row(i)[j];
            }
        }
        return os;
    }
    friend std::istream& operator>>(std::istream& is, matrix& a) {
        for (T& x : a.a_) is >> x;
        return is;
    }

private:
    int n_ = 0, m_ = 0;
    std::vector<T> a_;

    T* row(int i) { return a_.data() + static_cast<std::ptrdiff_t>(i) * m_; }
    const T* row(int i) const { return a_.data() + static_cast<std::ptrdiff_t>(i) * m_; }

    void check_row([[maybe_unused]] int i) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (i < 0 || i >= n_) throw std::out_of_range("zzlib::matrix: row index out of range");
#endif
    }
    void same_shape([[maybe_unused]] const matrix& b, [[maybe_unused]] const char* what) const {
#ifdef ZZ_LIBRARY_DEBUG
        if (n_ != b.n_ || m_ != b.m_) detail::matrix_fail_shape(what);
#endif
    }
    static constexpr void require_field() {
        static_assert(is_field_ops, "zzlib::matrix: linear algebra needs the default (+, *) semiring");
        static_assert(!is_integer,
                      "zzlib::matrix: rank / inverse / solve / gauss need division; use double, a modint or a fraction type");
    }

    static bool is_zero(const T& x) {
        if constexpr (is_float) {
            using std::abs;  // abs(Complex) is found by argument-dependent lookup
            return abs(x) <= eps;
        }
        else return x == T(0);
    }

    void swap_rows(int a, int b) { std::swap_ranges(row(a), row(a) + m_, row(b)); }

    // Pivot for column c among rows [r, n): largest |x| for floating point, first nonzero otherwise.
    int find_pivot(int r, int c) const {
        if constexpr (is_float) {
            using std::abs;
            int best = -1;
            eps_type best_abs = eps_type(0);
            for (int i = r; i < n_; ++i) {
                const eps_type v = abs(row(i)[c]);
                if (v > best_abs) { best_abs = v; best = i; }
            }
            return (best >= 0 && best_abs > eps) ? best : -1;
        } else {
            for (int i = r; i < n_; ++i)
                if (row(i)[c] != T(0)) return i;
            return -1;
        }
    }

    // Gauss-Jordan on columns [0, col_limit); the remaining columns are carried along.
    // Leaves *this in reduced row echelon form and returns the pivot columns.
    std::vector<int> eliminate(int col_limit) {
        std::vector<int> piv;
        int r = 0;
        for (int c = 0; c < col_limit && r < n_; ++c) {
            const int p = find_pivot(r, c);
            if (p < 0) {
                if constexpr (is_float)
                    for (int i = r; i < n_; ++i) row(i)[c] = T(0);
                continue;
            }
            if (p != r) swap_rows(p, r);
            T* rr = row(r);
            const T inv = T(1) / rr[c];
            rr[c] = T(1);
            for (int j = c + 1; j < m_; ++j) rr[j] *= inv;
            for (int i = 0; i < n_; ++i) {
                if (i == r) continue;
                T* ri = row(i);
                const T f = ri[c];
                if (f == T(0)) continue;
                ri[c] = T(0);
                for (int j = c + 1; j < m_; ++j) ri[j] -= f * rr[j];
            }
            piv.push_back(c);
            ++r;
        }
        return piv;
    }

    // Fraction-free elimination: exact for integers whenever the answer fits in T.
    T det_bareiss() const {
        using W = std::conditional_t<(sizeof(T) <= 8), __int128_t, T>;
        const int n = n_;
        std::vector<W> a(a_.begin(), a_.end());
        auto at = [&](int i, int j) -> W& { return a[static_cast<std::size_t>(i) * static_cast<std::size_t>(n) + static_cast<std::size_t>(j)]; };
        W prev = 1;
        bool neg = false;
        for (int k = 0; k < n; ++k) {
            int p = k;
            while (p < n && at(p, k) == 0) ++p;
            if (p == n) return T(0);
            if (p != k) {
                for (int j = 0; j < n; ++j) std::swap(at(p, j), at(k, j));
                neg = !neg;
            }
            for (int i = k + 1; i < n; ++i) {
                for (int j = k + 1; j < n; ++j) at(i, j) = (at(i, j) * at(k, k) - at(i, k) * at(k, j)) / prev;
                at(i, k) = 0;
            }
            prev = at(k, k);
        }
        const W d = n ? at(n - 1, n - 1) : W(1);
        return static_cast<T>(neg ? -d : d);
    }
};

template<class T>
using min_plus_matrix = matrix<T, min_plus_semiring<T>>;
template<class T>
using max_plus_matrix = matrix<T, max_plus_semiring<T>>;

// Determinant modulo any m >= 1 (not necessarily prime), by Euclidean row reduction.
// O(n^2 (n + log m)).
template<class S>
long long det_mod(const matrix<long long, S>& mat, long long m) {
#ifdef ZZ_LIBRARY_DEBUG
    if (mat.rows() != mat.cols()) detail::matrix_fail_shape("zzlib::det_mod needs a square matrix");
    if (m < 1) throw std::domain_error("zzlib::det_mod needs m >= 1");
#endif
    const int n = mat.rows();
    std::vector<std::vector<long long>> a(static_cast<std::size_t>(n), std::vector<long long>(static_cast<std::size_t>(n)));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            long long v = mat[i][j] % m;
            a[i][j] = v < 0 ? v + m : v;
        }
    auto mul = [m](long long x, long long y) { return static_cast<long long>(static_cast<__int128_t>(x) * y % m); };
    long long d = 1 % m;
    for (int c = 0; c < n; ++c) {
        for (int i = c + 1; i < n; ++i) {
            while (a[i][c] != 0) {
                const long long q = a[c][c] / a[i][c];
                if (q)
                    for (int j = c; j < n; ++j) {
                        a[c][j] -= mul(q, a[i][j]);
                        if (a[c][j] < 0) a[c][j] += m;
                    }
                std::swap(a[c], a[i]);
                d = d ? m - d : 0;
            }
        }
        if (a[c][c] == 0) return 0;
        d = mul(d, a[c][c]);
    }
    return d;
}

} // namespace zzlib

#endif // ZZ_LIBRARY_MATRIX_HPP
