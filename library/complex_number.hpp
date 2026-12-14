#ifndef ZZ_LIBRARY_COMPLEX_NUMBER_HPP
#define ZZ_LIBRARY_COMPLEX_NUMBER_HPP

#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

namespace zzlib {

namespace detail {

// True when x is a normal, finite, non-negative value: squares summed into x lost nothing to under/overflow.
template<class T>
constexpr bool complex_safe_square(T x) {
    return x >= std::numeric_limits<T>::min() && x <= std::numeric_limits<T>::max();
}

// Shortest round-trip digits of a finite x > 0, written as "d.ddde[+-]xx" (NUL-terminated).
template<class T>
void complex_shortest(T x, char* buf, std::size_t size) {
#ifdef __cpp_lib_to_chars
    // long double stays on printf: some MinGW builds lack a correct long double to_chars.
    if constexpr (!std::is_same_v<T, long double>) {
        *std::to_chars(buf, buf + size - 1, x, std::chars_format::scientific).ptr = '\0';
        return;
    }
#endif
    // Rounding a normal x to digits10 digits recovers any decimal of at most digits10 digits,
    // so the search can start there; subnormals have fewer bits and must start from 1.
    for (int p = x >= std::numeric_limits<T>::min() ? std::numeric_limits<T>::digits10 : 1; ; p++) {
        // MinGW's printf mishandles long double, so only long double goes through %Le.
        if constexpr (std::is_same_v<T, long double>) {
            std::snprintf(buf, size, "%.*Le", p - 1, x);
            if (p >= std::numeric_limits<T>::max_digits10 || std::strtold(buf, nullptr) == x) return;
        } else {
            std::snprintf(buf, size, "%.*e", p - 1, static_cast<double>(x));
            if (p >= std::numeric_limits<T>::max_digits10 || static_cast<T>(std::strtod(buf, nullptr)) == x) return;
        }
    }
}

// Writes x the way Python's repr(float) does ("3", "0.1", "1e+16", "-inf"); returns the end.
template<class T>
char* complex_write_float(char* out, T x) {
    if (std::isnan(x)) return std::memcpy(out, "nan", 3), out + 3;
    if (std::signbit(x)) *out++ = '-', x = -x;
    if (std::isinf(x)) return std::memcpy(out, "inf", 3), out + 3;
    if (x == 0) return *out++ = '0', out;

    char buf[64];
    complex_shortest(x, buf, sizeof(buf));
    char* e = std::strchr(buf, 'e');
    const int exponent = std::atoi(e + 1), decpt = exponent + 1;

    // Gather the digits (dropping the point and trailing zeros) to the front of buf.
    int n = 0;
    for (char* c = buf; c != e; c++) {
        if (*c != '.') buf[n++] = *c;
    }
    while (n > 1 && buf[n - 1] == '0') n--;

    auto put = [&](const char* s, int len) { std::memcpy(out, s, len), out += len; };
    auto zeros = [&](int len) { std::memset(out, '0', len), out += len; };
    if (decpt <= -4 || decpt > 16) {
        *out++ = buf[0];
        if (n > 1) *out++ = '.', put(buf + 1, n - 1);
        const int a = std::abs(exponent);
        *out++ = 'e', *out++ = exponent < 0 ? '-' : '+';
        if (a >= 1000) *out++ = char('0' + a / 1000);
        if (a >= 100) *out++ = char('0' + a / 100 % 10);
        *out++ = char('0' + a / 10 % 10), *out++ = char('0' + a % 10);
    } else if (decpt <= 0) {
        put("0.", 2), zeros(-decpt), put(buf, n);
    } else if (decpt >= n) {
        put(buf, n), zeros(decpt - n);
    } else {
        put(buf, decpt), *out++ = '.', put(buf + decpt, n - decpt);
    }
    return out;
}

template<class T>
char* complex_write(char* out, T x) {
    if constexpr (std::is_floating_point_v<T>) return complex_write_float(out, x);
    else return std::to_chars(out, out + 64, x).ptr;
}

template<class T>
bool complex_is_negative(T x) {
    if constexpr (std::is_floating_point_v<T>) return std::signbit(x) && !std::isnan(x);
    else return x < 0;
}

template<class T>
T complex_strto(const char* s, char** end) {
    if constexpr (std::is_same_v<T, float>) return std::strtof(s, end);
    else if constexpr (std::is_same_v<T, double>) return std::strtod(s, end);
    else return std::strtold(s, end);
}

inline bool complex_is_digit(char c) { return c >= '0' && c <= '9'; }

// Parses one real number in [p, end); advances p past it. Rejects hex and inner spaces.
template<class T>
bool complex_parse_number(const char*& p, const char* end, T& res) {
    const char* i = p;
    if (i < end && (*i == '+' || *i == '-')) i++;
    if (i >= end) return false;
    const char c = *i;
    if constexpr (std::is_floating_point_v<T>) {
        if (!(complex_is_digit(c) || c == '.' || c == 'i' || c == 'I' || c == 'n' || c == 'N')) return false;
        if (c == '0' && i + 1 < end && (i[1] == 'x' || i[1] == 'X')) return false;
        char* q = nullptr;
        const T v = complex_strto<T>(p, &q);
        if (q == p || q > end) return false;
        p = q, res = v;
        return true;
    } else {
        if (!complex_is_digit(c)) return false;
        const bool negative = *p == '-';
        T v = 0;
        for (; i < end && complex_is_digit(*i); i++) v = v * 10 + (*i - '0');
        p = i, res = negative ? -v : v;
        return true;
    }
}

// Python's complex(str) grammar: "a", "bj", "a+bj", "a-j", "j", optionally in parentheses.
// s must be NUL-terminated at or after s + len (strtod reads up to a non-number character).
template<class T>
bool complex_parse(const char* s, std::size_t len, T& re, T& im) {
    const char *l = s, *r = s + len;
    auto trim = [&] {
        while (l < r && std::isspace(static_cast<unsigned char>(*l))) l++;
        while (r > l && std::isspace(static_cast<unsigned char>(r[-1]))) r--;
    };
    trim();
    if (l < r && *l == '(') {
        if (r[-1] != ')') return false;
        l++, r--;
        trim();
    }
    if (l == r) return false;

    auto is_j = [&](const char* p) { return p < r && (*p == 'j' || *p == 'J'); };
    const char* p = l;
    T x{};
    re = T(0), im = T(0);

    if (complex_parse_number(p, r, x)) {
        if (p == r) return re = x, true;
        if (is_j(p)) return im = x, p + 1 == r;
        if (*p != '+' && *p != '-') return false;
        re = x;
        if (!complex_parse_number(p, r, im)) im = *p++ == '-' ? T(-1) : T(1);
        return is_j(p) && p + 1 == r;
    }

    // Bare "j", "+j" or "-j".
    if (*l == '+' || *l == '-') p++;
    if (!is_j(p) || p + 1 != r) return false;
    im = *l == '-' ? T(-1) : T(1);
    return true;
}

}

template<class T>
struct Complex {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>, "Complex<T> needs an integer or floating-point T");

    T real, imag;

    constexpr Complex(T real = T(0), T imag = T(0)) : real(real), imag(imag) {}

    template<class U, class = std::enable_if_t<!std::is_same_v<U, T>>>
    explicit constexpr Complex(Complex<U> z) : real(static_cast<T>(z.real)), imag(static_cast<T>(z.imag)) {}

    explicit Complex(std::string_view s) {
        const std::string buf(s);  // strtod needs a NUL terminator
        if (!detail::complex_parse(buf.c_str(), buf.size(), real, imag)) {
            throw std::invalid_argument("complex() arg is a malformed string");
        }
    }

    static Complex rect(T r, T phi) {
        require_float();
        return Complex(r * std::cos(phi), r * std::sin(phi));
    }

    constexpr Complex conjugate() const { return Complex(real, -imag); }
    explicit constexpr operator bool() const { return real != T(0) || imag != T(0); }

    // ---------- arithmetic ----------
    // Everything takes Complex by value: it is two scalars and travels in registers.

    friend constexpr Complex operator+(Complex a) { return a; }
    friend constexpr Complex operator-(Complex a) { return Complex(-a.real, -a.imag); }

    constexpr Complex& operator+=(Complex b) { real += b.real, imag += b.imag; return *this; }
    constexpr Complex& operator-=(Complex b) { real -= b.real, imag -= b.imag; return *this; }
    constexpr Complex& operator*=(Complex b) { return *this = *this * b; }
    Complex& operator/=(Complex b) { return *this = *this / b; }
    constexpr Complex& operator+=(T b) { real += b; return *this; }
    constexpr Complex& operator-=(T b) { real -= b; return *this; }
    constexpr Complex& operator*=(T b) { real *= b, imag *= b; return *this; }
    Complex& operator/=(T b) { return *this = *this / b; }

    friend constexpr Complex operator+(Complex a, Complex b) { return a += b; }
    friend constexpr Complex operator+(Complex a, T b) { return a += b; }
    friend constexpr Complex operator+(T a, Complex b) { return b += a; }

    friend constexpr Complex operator-(Complex a, Complex b) { return a -= b; }
    friend constexpr Complex operator-(Complex a, T b) { return a -= b; }
    friend constexpr Complex operator-(T a, Complex b) { return Complex(a - b.real, -b.imag); }

    // Plain formula: unlike std::complex, no NaN-recovery call to __muldc3.
    friend constexpr Complex operator*(Complex a, Complex b) {
        return Complex(a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real);
    }
    friend constexpr Complex operator*(Complex a, T b) { return a *= b; }
    friend constexpr Complex operator*(T a, Complex b) { return b *= a; }

    // Fast path a * conj(b) / |b|^2 with one division; when |b|^2 under/overflows,
    // falls back to Smith's scaling (the method of CPython's _Py_c_quot).
    friend Complex operator/(Complex a, Complex b) {
        require_float();
#ifdef ZZ_LIBRARY_DEBUG
        if (b.real == T(0) && b.imag == T(0)) throw std::domain_error("complex division by zero");
#endif
        const T den = b.real * b.real + b.imag * b.imag;
        if (__builtin_expect(detail::complex_safe_square(den), 1)) {
            const T inv = T(1) / den;
            return Complex((a.real * b.real + a.imag * b.imag) * inv, (a.imag * b.real - a.real * b.imag) * inv);
        }
        return smith_divide(a, b);
    }
    friend Complex operator/(Complex a, T b) {
        require_float();
#ifdef ZZ_LIBRARY_DEBUG
        if (b == T(0)) throw std::domain_error("complex division by zero");
#endif
        const T inv = T(1) / b;
        return Complex(a.real * inv, a.imag * inv);
    }
    friend Complex operator/(T a, Complex b) { return Complex(a) / b; }

    // ---------- comparison (no ordering, like Python) ----------

    friend constexpr bool operator==(Complex a, Complex b) { return a.real == b.real && a.imag == b.imag; }
    friend constexpr bool operator==(Complex a, T b) { return a.real == b && a.imag == T(0); }
    friend constexpr bool operator==(T a, Complex b) { return b == a; }
    friend constexpr bool operator!=(Complex a, Complex b) { return !(a == b); }
    friend constexpr bool operator!=(Complex a, T b) { return !(a == b); }
    friend constexpr bool operator!=(T a, Complex b) { return !(b == a); }

    // ---------- power ----------

    // Integer exponent: fast power. Floats follow CPython (fast power only for |n| <= 100).
    template<class U, std::enable_if_t<std::is_integral_v<U>, int> = 0>
    friend Complex pow(Complex a, U n) {
        if constexpr (std::is_floating_point_v<T>) {
            if (n > 100 || n < -100) return pow(a, Complex(static_cast<T>(n)));
            if (n < 0) return Complex(T(1)) / powu(a, static_cast<unsigned long long>(-static_cast<long long>(n)));
            return powu(a, static_cast<unsigned long long>(n));
        } else {
#ifdef ZZ_LIBRARY_DEBUG
            if (n < 0) throw std::domain_error("negative power of an integer complex");
#endif
            return powu(a, static_cast<unsigned long long>(n));
        }
    }
    template<class U, std::enable_if_t<std::is_floating_point_v<U>, int> = 0>
    friend Complex pow(Complex a, U e) { return pow(a, Complex(static_cast<T>(e))); }

    // Same formula as CPython's _Py_c_pow.
    friend Complex pow(Complex a, Complex b) {
        require_float();
        if (b.real == T(0) && b.imag == T(0)) return Complex(T(1));
        if (a.real == T(0) && a.imag == T(0)) {
#ifdef ZZ_LIBRARY_DEBUG
            if (b.imag != T(0) || b.real < T(0)) throw std::domain_error("0.0 to a negative or complex power");
#endif
            return Complex();
        }
        const T vabs = abs(a);
        T len = std::pow(vabs, b.real);
        const T at = std::atan2(a.imag, a.real);
        T phase = at * b.real;
        if (b.imag != T(0)) {
            len /= std::exp(at * b.imag);
            phase += b.imag * std::log(vabs);
        }
        return Complex(len * std::cos(phase), len * std::sin(phase));
    }
    template<class U, std::enable_if_t<std::is_arithmetic_v<U>, int> = 0>
    friend Complex pow(U a, Complex b) { return pow(Complex(static_cast<T>(a)), b); }

    // ---------- magnitude ----------

    // sqrt(norm) when the squares are safe, otherwise the slower overflow-proof hypot.
    friend T abs(Complex a) {
        require_float();
        const T n = norm(a);
        return __builtin_expect(detail::complex_safe_square(n), 1) ? std::sqrt(n) : std::hypot(a.real, a.imag);
    }
    friend constexpr T norm(Complex a) { return a.real * a.real + a.imag * a.imag; }

    // ---------- cmath ----------

    friend T phase(Complex a) {
        require_float();
        return std::atan2(a.imag, a.real);
    }
    friend std::pair<T, T> polar(Complex a) { return {abs(a), phase(a)}; }

    friend Complex exp(Complex a) { return wrap(std::exp(to_std(a))); }
    friend Complex log(Complex a) { return wrap(std::log(to_std(a))); }
    friend Complex log(Complex a, Complex base) { return log(a) / log(base); }
    friend Complex log10(Complex a) { return wrap(std::log10(to_std(a))); }
    friend Complex sqrt(Complex a) { return wrap(std::sqrt(to_std(a))); }

    friend Complex sin(Complex a) { return wrap(std::sin(to_std(a))); }
    friend Complex cos(Complex a) { return wrap(std::cos(to_std(a))); }
    friend Complex tan(Complex a) { return wrap(std::tan(to_std(a))); }
    friend Complex asin(Complex a) { return wrap(std::asin(to_std(a))); }
    friend Complex acos(Complex a) { return wrap(std::acos(to_std(a))); }
    friend Complex atan(Complex a) { return wrap(std::atan(to_std(a))); }

    friend Complex sinh(Complex a) { return wrap(std::sinh(to_std(a))); }
    friend Complex cosh(Complex a) { return wrap(std::cosh(to_std(a))); }
    friend Complex tanh(Complex a) { return wrap(std::tanh(to_std(a))); }
    friend Complex asinh(Complex a) { return wrap(std::asinh(to_std(a))); }
    friend Complex acosh(Complex a) { return wrap(std::acosh(to_std(a))); }
    friend Complex atanh(Complex a) { return wrap(std::atanh(to_std(a))); }

    friend bool isnan(Complex a) {
        require_float();
        return std::isnan(a.real) || std::isnan(a.imag);
    }
    friend bool isinf(Complex a) {
        require_float();
        return std::isinf(a.real) || std::isinf(a.imag);
    }
    friend bool isfinite(Complex a) {
        require_float();
        return std::isfinite(a.real) && std::isfinite(a.imag);
    }

    // Same rule as Python's cmath.isclose.
    friend bool isclose(Complex a, Complex b, T rel_tol = T(1e-9), T abs_tol = T(0)) {
        require_float();
        if (a == b) return true;
        if (isinf(a) || isinf(b)) return false;
        const T diff = abs(a - b);
        return diff <= rel_tol * abs(b) || diff <= rel_tol * abs(a) || diff <= abs_tol;
    }

    // ---------- text ----------

    // Same layout as Python's repr(complex): "2j", "(3+4j)", "(1-1j)".
    friend std::string str(Complex a) {
        char buf[text_capacity];
        return std::string(buf, a.write(buf));
    }

    friend std::ostream& operator<<(std::ostream& os, Complex a) {
        char buf[text_capacity];
        return os << std::string_view(buf, a.write(buf) - buf);
    }

    friend std::istream& operator>>(std::istream& is, Complex& a) {
        std::string s;
        if (!(is >> s)) return is;
        T re, im;
        if (detail::complex_parse(s.c_str(), s.size(), re, im)) a = Complex(re, im);
        else is.setstate(std::ios::failbit);
        return is;
    }

private:
    static constexpr std::size_t text_capacity = 160;  // two numbers of at most 64 characters each, plus "(+j)"

    static constexpr void require_float() {
        static_assert(std::is_floating_point_v<T>, "this Complex operation needs a floating-point T");
    }

    char* write(char* out) const {
        if (real == T(0) && !detail::complex_is_negative(real)) {
            out = detail::complex_write(out, imag);
            *out++ = 'j';
            return out;
        }
        *out++ = '(';
        out = detail::complex_write(out, real);
        if (!detail::complex_is_negative(imag)) *out++ = '+';
        out = detail::complex_write(out, imag);
        *out++ = 'j', *out++ = ')';
        return out;
    }

    // Slow path of operator/: never squares b, so it survives |b| near the float limits.
    static Complex smith_divide(Complex a, Complex b) {
        if (std::fabs(b.real) >= std::fabs(b.imag)) {
            const T ratio = b.imag / b.real, inv = T(1) / (b.real + b.imag * ratio);
            return Complex((a.real + a.imag * ratio) * inv, (a.imag - a.real * ratio) * inv);
        }
        // Also reached when b has a NaN; the result is then NaN.
        const T ratio = b.real / b.imag, inv = T(1) / (b.real * ratio + b.imag);
        return Complex((a.real * ratio + a.imag) * inv, (a.imag * ratio - a.real) * inv);
    }

    static constexpr Complex powu(Complex a, unsigned long long n) {
        Complex res(T(1));
        for (; n; n >>= 1, a = a * a) {
            if (n & 1) res = res * a;
        }
        return res;
    }

    static std::complex<T> to_std(Complex a) {
        require_float();
        return std::complex<T>(a.real, a.imag);
    }
    static Complex wrap(std::complex<T> a) { return Complex(a.real(), a.imag()); }
};

template<class A> Complex(A) -> Complex<A>;
template<class A, class B> Complex(A, B) -> Complex<std::common_type_t<A, B>>;

using cd = Complex<double>;

template<class T>
Complex<T> rect(T r, T phi) { return Complex<T>::rect(r, phi); }

}

namespace std {

template<class T>
struct hash<zzlib::Complex<T>> {
    size_t operator()(zzlib::Complex<T> z) const {
        const size_t a = hash<T>{}(z.real), b = hash<T>{}(z.imag);
        return a ^ (b + 0x9e3779b97f4a7c15ULL + (a << 6) + (a >> 2));
    }
};

}

// Python-style imaginary literal: 3 + 4_j, 1.5_j.
inline constexpr zzlib::Complex<double> operator""_j(long double x) {
    return zzlib::Complex<double>(0.0, static_cast<double>(x));
}
inline constexpr zzlib::Complex<double> operator""_j(unsigned long long x) {
    return zzlib::Complex<double>(0.0, static_cast<double>(x));
}

#endif
