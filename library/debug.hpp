// debug.hpp — Competitive programming debugging utilities (single-file, C++17).
//
// Enable by compiling with -DLOCAL. Without it, all macros are no-ops and can remain in submitted code.
// Recommended local build: g++ -std=c++17 -DLOCAL -D_GLIBCXX_DEBUG -fsanitize=address,undefined a.cpp
//
// ── Variables ──────────────────────────────────────────
//   debug(a, b, c);              [L12 solve] a = 1, b = {1,2,3}, c = {{1,2},{3,4}}
//   debug_if(cond, a, b);        Print only when cond is true.
//   debug_limit(k, a, b);        Print at most k times per source line, then print one suppression notice.
//   debug_once(a, b);            Print only once per source line.
//   ensure(cond, a, b);          If cond is false, print the location, condition, and values, then abort.
//
// ── 2D / 3D grids (with row and column indices and aligned values) ──
//   debug2(g);                   Infer dimensions for vector / array / deque; provide sizes for C arrays.
//   debug2(g, n, m);             Print rows 0..n-1 and columns 0..m-1.
//   debug2(g, r1, r2, c1, c2);   Print the closed range [r1,r2] x [c1,c2] (use this for 1-based grids).
//   debug3(a);  debug3(a, x, y, z);  debug3(a, x1, x2, y1, y2, z1, z2);   Print one layer at a time.
//   Grid chars are unquoted and bools are printed as 1/0 for easier inspection of grids and DP tables.
//
// ── Recursion tracing ──────────────────────────────────
//   int fib(int n) {
//       TRACE(n);                          // Put this on the first line to print entry and indentation.
//       if (n < 2) trace_return(n);        // trace_return(x) logs and returns x; use trace_return() in void functions.
//       trace_return(fib(n-1) + fib(n-2));
//   }
//   TRACE_DEPTH() returns the current recursion depth.
//
// ── Timing and memory ──────────────────────────────────
//   TIMER("name");               Print elapsed time when the scope exits; the label is optional.
//   TIC(); ... TOC("label");     Print time since the previous TIC (or program start).
//   MEM_USAGE("label");          Print current / peak RSS and peak virtual memory (Linux only).
//
// ── Custom structs ─────────────────────────────────────
//   struct Edge { int u, v; long long w; };
//   DEBUG_STRUCT(Edge, u, v, w)  // Place at global scope after the struct definition and before its first debug call; up to 16 fields.
//   Types with operator<< (such as modint or complex) do not need registration.
//
// All output goes to cerr. Each call is assembled completely before being written.

#ifndef ZZ_DEBUG_HPP
#define ZZ_DEBUG_HPP

// #include <utility>

#ifndef LOCAL

#define debug(...) '*'
#define debug_if(...) '*'
#define debug_limit(...) '*'
#define debug_once(...) '*'
#define debug2(...) '*'
#define debug3(...) '*'
#define ensure(...) '~'
#define DEBUG_STRUCT(...)
#define TRACE(...)
#define trace_return(...) return __VA_ARGS__
#define TRACE_DEPTH() 0
#define TIMER(...)
#define TIC() ((void)0)
#define TOC(...) ((void)0)
#define MEM_USAGE(...) ((void)0)

#else

// #include <algorithm>
// #include <array>
// #include <bitset>
// #include <cctype>
// #include <chrono>
// #include <complex>
// #include <cstddef>
// #include <cstdlib>
// #include <deque>
// #include <fstream>
// #include <iomanip>
// #include <iostream>
// #include <map>
// #include <optional>
// #include <queue>
// #include <sstream>
// #include <stack>
// #include <string>
// #include <string_view>
// #include <tuple>
// #include <type_traits>
// #include <variant>
// #include <vector>

#ifndef DEBUG_PRECISION
#define DEBUG_PRECISION 12  // Significant digits for floating-point values.
#endif

namespace debug_detail {

// ───────────── Output buffering ─────────────

struct Context {
    std::string buf;
    void put(char c) { buf.push_back(c); }
    void write(const char* s) { buf += s; }
    void write(const std::string& s) { buf += s; }
};

inline void emit(const Context& ctx) {
    std::cerr.write(ctx.buf.data(), static_cast<std::streamsize>(ctx.buf.size()));
    std::cerr.flush();
}

inline void write_prefix(Context& ctx, int line, const char* func) {
    ctx.write("[L");
    ctx.write(std::to_string(line));
    ctx.put(' ');
    ctx.write(func);
    ctx.write("] ");
}

// ───────────── Type traits ─────────────

template<class T> struct is_pair : std::false_type {};
template<class A, class B> struct is_pair<std::pair<A, B>> : std::true_type {};

template<class T> struct is_bitset : std::false_type {};
template<std::size_t N> struct is_bitset<std::bitset<N>> : std::true_type {};

template<class T> struct is_optional : std::false_type {};
template<class T> struct is_optional<std::optional<T>> : std::true_type {};

template<class T> struct is_variant : std::false_type {};
template<class... T> struct is_variant<std::variant<T...>> : std::true_type {};

template<class T> struct is_queue : std::false_type {};
template<class T, class C> struct is_queue<std::queue<T, C>> : std::true_type {};

template<class T> struct is_stack : std::false_type {};
template<class T, class C> struct is_stack<std::stack<T, C>> : std::true_type {};

template<class T> struct is_pq : std::false_type {};
template<class T, class C, class Cmp> struct is_pq<std::priority_queue<T, C, Cmp>> : std::true_type {};

template<class T, class = void> struct is_map : std::false_type {};
template<class T> struct is_map<T, std::void_t<typename T::key_type, typename T::mapped_type>> : std::true_type {};

template<class T, class = void> struct is_iterable : std::false_type {};
template<class T> struct is_iterable<T, std::void_t<
    decltype(std::begin(std::declval<const T&>())),
    decltype(std::end(std::declval<const T&>()))>> : std::true_type {};

template<class T, class = void> struct is_tuple_like : std::false_type {};
template<class T> struct is_tuple_like<T, std::void_t<decltype(std::tuple_size<T>::value)>> : std::true_type {};

template<class T, class = void> struct has_ostream : std::false_type {};
template<class T> struct has_ostream<T, std::void_t<
    decltype(std::declval<std::ostream&>() << std::declval<const T&>())>> : std::true_type {};

template<class T> struct StructPrinter { static constexpr bool enabled = false; };
template<class T> struct has_debug_struct : std::bool_constant<StructPrinter<T>::enabled> {};

template<class T> struct always_false : std::false_type {};

template<class T>
void print(Context& ctx, const T& value);

// ───────────── Basic types ─────────────

inline void print_int128(Context& ctx, __int128_t value) {
    if (value == 0) { ctx.put('0'); return; }
    bool negative = value < 0;
    __uint128_t x = negative ? static_cast<__uint128_t>(-(value + 1)) + 1 : static_cast<__uint128_t>(value);
    char buffer[48];
    std::size_t n = 0;
    while (x) { buffer[n++] = static_cast<char>('0' + static_cast<int>(x % 10)); x /= 10; }
    if (negative) ctx.put('-');
    while (n) ctx.put(buffer[--n]);
}

inline void print_uint128(Context& ctx, __uint128_t value) {
    if (value == 0) { ctx.put('0'); return; }
    char buffer[48];
    std::size_t n = 0;
    while (value) { buffer[n++] = static_cast<char>('0' + static_cast<int>(value % 10)); value /= 10; }
    while (n) ctx.put(buffer[--n]);
}

inline void put_escaped(Context& ctx, char c, char quote) {
    if (c == '\\' || c == quote) { ctx.put('\\'); ctx.put(c); }
    else if (c == '\n') ctx.write("\\n");
    else if (c == '\t') ctx.write("\\t");
    else if (c == '\r') ctx.write("\\r");
    else if (c == '\0') ctx.write("\\0");
    else ctx.put(c);
}

inline void print_char(Context& ctx, char value) {
    ctx.put('\'');
    put_escaped(ctx, value, '\'');
    ctx.put('\'');
}

inline void print_string(Context& ctx, std::string_view value) {
    ctx.put('"');
    for (char c : value) put_escaped(ctx, c, '"');
    ctx.put('"');
}

inline void print_string(Context& ctx, const char* value) {
    if (value == nullptr) ctx.write("nullptr");
    else print_string(ctx, std::string_view(value));
}

template<class F>
void print_float(Context& ctx, F value) {
    std::ostringstream out;
    out << std::setprecision(DEBUG_PRECISION) << value;
    ctx.write(out.str());
}

// ───────────── Containers ─────────────

template<class T>
void print_range(Context& ctx, const T& value) {
    ctx.put('{');
    bool first = true;
    for (const auto& item : value) {
        if (!first) ctx.put(',');
        first = false;
        if constexpr (is_map<T>::value) {
            print(ctx, item.first);
            ctx.write(": ");
            print(ctx, item.second);
        } else {
            print(ctx, item);
        }
    }
    ctx.put('}');
}

template<class T>
void print_queue(Context& ctx, T q) {  // Copies the queue and pops items from front to back.
    ctx.put('{');
    bool first = true;
    while (!q.empty()) {
        if (!first) ctx.put(',');
        first = false;
        print(ctx, q.front());
        q.pop();
    }
    ctx.put('}');
}

template<class T>
void print_stack(Context& ctx, T s) {  // Prints items from bottom to top.
    std::vector<typename T::value_type> items;
    while (!s.empty()) { items.push_back(s.top()); s.pop(); }
    std::reverse(items.begin(), items.end());
    print_range(ctx, items);
}

template<class T>
void print_pq(Context& ctx, T q) {  // Prints items in pop order, starting at the top.
    ctx.put('{');
    bool first = true;
    while (!q.empty()) {
        if (!first) ctx.put(',');
        first = false;
        print(ctx, q.top());
        q.pop();
    }
    ctx.put('}');
}

template<class T, std::size_t... I>
void print_tuple(Context& ctx, const T& value, std::index_sequence<I...>) {
    ctx.put('{');
    ((I ? ctx.put(',') : void(), print(ctx, std::get<I>(value))), ...);
    ctx.put('}');
}

template<class T>
void print(Context& ctx, const T& value) {
    using U = std::remove_cv_t<T>;

    if constexpr (std::is_same_v<U, bool>) {
        ctx.write(value ? "true" : "false");
    } else if constexpr (std::is_same_v<U, char>) {
        print_char(ctx, value);
    } else if constexpr (std::is_same_v<U, signed char>) {
        ctx.write(std::to_string(static_cast<int>(value)));
    } else if constexpr (std::is_same_v<U, unsigned char>) {
        ctx.write(std::to_string(static_cast<unsigned>(value)));
    } else if constexpr (std::is_same_v<U, __int128_t>) {
        print_int128(ctx, value);
    } else if constexpr (std::is_same_v<U, __uint128_t>) {
        print_uint128(ctx, value);
    } else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view>) {
        print_string(ctx, std::string_view(value));
    } else if constexpr (std::is_array_v<U> && std::is_same_v<std::remove_cv_t<std::remove_extent_t<U>>, char>) {
        std::size_t n = 0;
        while (n < std::extent_v<U> && value[n]) ++n;
        print_string(ctx, std::string_view(value, n));
    } else if constexpr (std::is_pointer_v<U> && std::is_same_v<std::remove_cv_t<std::remove_pointer_t<U>>, char>) {
        print_string(ctx, static_cast<const char*>(value));
    } else if constexpr (std::is_pointer_v<U> && (std::is_object_v<std::remove_pointer_t<U>> || std::is_void_v<std::remove_pointer_t<U>>)) {
        if (value == nullptr) ctx.write("nullptr");
        else {
            std::ostringstream out;
            out << static_cast<const void*>(value);
            ctx.write(out.str());
        }
    } else if constexpr (std::is_same_v<U, std::nullptr_t>) {
        ctx.write("nullptr");
    } else if constexpr (std::is_floating_point_v<U>) {
        print_float(ctx, value);
    } else if constexpr (std::is_integral_v<U>) {
        if constexpr (std::is_signed_v<U>) ctx.write(std::to_string(static_cast<long long>(value)));
        else ctx.write(std::to_string(static_cast<unsigned long long>(value)));
    } else if constexpr (std::is_enum_v<U>) {
        print(ctx, static_cast<std::underlying_type_t<U>>(value));
    } else if constexpr (is_pair<U>::value) {
        ctx.put('{');
        print(ctx, value.first);
        ctx.put(',');
        print(ctx, value.second);
        ctx.put('}');
    } else if constexpr (is_bitset<U>::value) {
        ctx.write("0b");
        for (std::size_t i = value.size(); i-- > 0;) ctx.put(value[i] ? '1' : '0');
    } else if constexpr (is_optional<U>::value) {
        if (value) print(ctx, *value);
        else ctx.write("nullopt");
    } else if constexpr (std::is_same_v<U, std::monostate>) {
        ctx.write("monostate");
    } else if constexpr (is_variant<U>::value) {
        if (value.valueless_by_exception()) ctx.write("valueless");
        else std::visit([&](const auto& x) { print(ctx, x); }, value);
    } else if constexpr (is_queue<U>::value) {
        print_queue(ctx, value);
    } else if constexpr (is_stack<U>::value) {
        print_stack(ctx, value);
    } else if constexpr (is_pq<U>::value) {
        print_pq(ctx, value);
    } else if constexpr (has_debug_struct<U>::value) {
        StructPrinter<U>::print(ctx, value);
    } else if constexpr (is_iterable<U>::value) {
        print_range(ctx, value);
    } else if constexpr (is_tuple_like<U>::value) {
        print_tuple(ctx, value, std::make_index_sequence<std::tuple_size<U>::value>{});
    } else if constexpr (has_ostream<U>::value) {
        std::ostringstream out;
        out << value;
        ctx.write(out.str());
    } else {
        static_assert(always_false<U>::value,
                      "debug.hpp: unsupported type; define operator<< or register it with DEBUG_STRUCT(Type, fields...)");
    }
}

// ───────────── Variable names ─────────────

inline std::string trim(const std::string& s) {
    std::size_t l = 0, r = s.size();
    while (l < r && std::isspace(static_cast<unsigned char>(s[l]))) ++l;
    while (r > l && std::isspace(static_cast<unsigned char>(s[r - 1]))) --r;
    return s.substr(l, r - l);
}

// Split "a, f(x, y), v[i]" at top-level commas.
inline std::vector<std::string> split_names(const char* s) {
    std::vector<std::string> result;
    std::string cur;
    int depth = 0;
    char quote = 0;
    for (; *s; ++s) {
        char c = *s;
        if (quote) {
            cur += c;
            if (c == '\\' && s[1]) cur += *++s;
            else if (c == quote) quote = 0;
            continue;
        }
        if (c == '"' || c == '\'') { quote = c; cur += c; continue; }
        if (c == '(' || c == '[' || c == '{') ++depth;
        else if (c == ')' || c == ']' || c == '}') --depth;
        if (c == ',' && depth == 0) { result.push_back(trim(cur)); cur.clear(); continue; }
        cur += c;
    }
    if (!trim(cur).empty() || !result.empty()) result.push_back(trim(cur));
    return result;
}

inline std::string first_name(const char* names) {
    auto v = split_names(names);
    return v.empty() ? std::string("?") : v[0];
}

// Print "a = 1, b = {1,2}"; if the name and value counts differ (for example, due to a template comma), fall back to "[names] = 1, {1,2}".
template<class... T>
void print_named(Context& ctx, const char* names, const T&... values) {
    if constexpr (sizeof...(T) > 0) {
        auto v = split_names(names);
        const bool ok = v.size() == sizeof...(T);
        if (!ok) {
            ctx.put('[');
            ctx.write(names);
            ctx.write("] = ");
        }
        std::size_t i = 0;
        bool first = true;
        auto one = [&](const auto& x) {
            if (!first) ctx.write(", ");
            first = false;
            if (ok) {
                ctx.write(v[i]);
                ctx.write(" = ");
            }
            ++i;
            print(ctx, x);
        };
        (one(values), ...);
    }
}

// ───────────── debug / ensure ─────────────

struct Site {
    const char* file;
    int line;
    const char* func;
    const char* names;

    template<class... T>
    void operator()(const T&... values) const {
        Context ctx;
        write_prefix(ctx, line, func);
        print_named(ctx, names, values...);
        ctx.put('\n');
        emit(ctx);
    }
};

struct EnsureCall {
    Site site;
    const char* cond;

    template<class... T>
    [[noreturn]] void operator()(const T&... values) const {
        Context ctx;
        ctx.write("[ensure failed] ");
        ctx.write(cond);
        ctx.write("\n  at ");
        ctx.write(site.file);
        ctx.put(':');
        ctx.write(std::to_string(site.line));
        ctx.write(" in ");
        ctx.write(site.func);
        ctx.put('\n');
        if constexpr (sizeof...(T) > 0) {
            ctx.write("  ");
            print_named(ctx, site.names, values...);
            ctx.put('\n');
        }
        emit(ctx);
        std::abort();
    }
};

// ───────────── debug2 / debug3 ─────────────

template<class V>
void print_cell(Context& ctx, const V& v) {
    using U = std::remove_cv_t<V>;
    if constexpr (std::is_same_v<U, char>) ctx.put(v);
    else if constexpr (std::is_same_v<U, bool>) ctx.put(v ? '1' : '0');
    else print(ctx, v);
}

inline void pad_left(std::string& out, const std::string& s, std::size_t width) {
    if (s.size() < width) out.append(width - s.size(), ' ');
    out += s;
}

// Closed range [r1,r2] x [c1,c2].
template<class A>
void mat2_block(std::string& out, const A& a, long long r1, long long r2, long long c1, long long c2) {
    if (r2 < r1 || c2 < c1) { out += "  (empty)\n"; return; }
    const std::size_t R = static_cast<std::size_t>(r2 - r1 + 1), C = static_cast<std::size_t>(c2 - c1 + 1);
    std::vector<std::string> cell(R * C);
    std::vector<std::size_t> w(C);
    for (std::size_t j = 0; j < C; ++j) w[j] = std::to_string(c1 + static_cast<long long>(j)).size();
    for (std::size_t i = 0; i < R; ++i) {
        for (std::size_t j = 0; j < C; ++j) {
            Context c;
            print_cell(c, a[r1 + static_cast<long long>(i)][c1 + static_cast<long long>(j)]);
            w[j] = std::max(w[j], c.buf.size());
            cell[i * C + j] = std::move(c.buf);
        }
    }
    const std::size_t iw = std::max(std::to_string(r1).size(), std::to_string(r2).size());
    out.append(iw + 2, ' ');
    for (std::size_t j = 0; j < C; ++j) {
        out += ' ';
        pad_left(out, std::to_string(c1 + static_cast<long long>(j)), w[j]);
    }
    out += '\n';
    for (std::size_t i = 0; i < R; ++i) {
        pad_left(out, std::to_string(r1 + static_cast<long long>(i)), iw);
        out += " |";
        for (std::size_t j = 0; j < C; ++j) {
            out += ' ';
            pad_left(out, cell[i * C + j], w[j]);
        }
        out += '\n';
    }
}

inline std::string range_str(long long l, long long r) {
    return "[" + std::to_string(l) + ".." + std::to_string(r) + "]";
}

struct Mat2Call {
    Site site;

    template<class A, class... I>
    void operator()(const A& a, const I&... idx) const {
        static_assert(sizeof...(I) == 0 || sizeof...(I) == 2 || sizeof...(I) == 4,
                      "debug2(a) / debug2(a, rows, cols) / debug2(a, r1, r2, c1, c2)");
        const long long v[] = {static_cast<long long>(idx)..., 0};
        (void)v;
        long long r1 = 0, r2 = -1, c1 = 0, c2 = -1;
        if constexpr (sizeof...(I) == 0) {
            r2 = static_cast<long long>(std::size(a)) - 1;
            c2 = r2 >= 0 ? static_cast<long long>(std::size(a[0])) - 1 : -1;
        } else if constexpr (sizeof...(I) == 2) {
            r2 = v[0] - 1;
            c2 = v[1] - 1;
        } else {
            r1 = v[0]; r2 = v[1]; c1 = v[2]; c2 = v[3];
        }
        Context ctx;
        write_prefix(ctx, site.line, site.func);
        ctx.write(first_name(site.names));
        ctx.write("  rows " + range_str(r1, r2) + "  cols " + range_str(c1, c2) + "\n");
        mat2_block(ctx.buf, a, r1, r2, c1, c2);
        emit(ctx);
    }
};

struct Mat3Call {
    Site site;

    template<class A, class... I>
    void operator()(const A& a, const I&... idx) const {
        static_assert(sizeof...(I) == 0 || sizeof...(I) == 3 || sizeof...(I) == 6,
                      "debug3(a) / debug3(a, x, y, z) / debug3(a, x1, x2, y1, y2, z1, z2)");
        const long long v[] = {static_cast<long long>(idx)..., 0};
        (void)v;
        long long x1 = 0, x2 = -1, y1 = 0, y2 = -1, z1 = 0, z2 = -1;
        if constexpr (sizeof...(I) == 0) {
            x2 = static_cast<long long>(std::size(a)) - 1;
            y2 = x2 >= 0 ? static_cast<long long>(std::size(a[0])) - 1 : -1;
            z2 = y2 >= 0 ? static_cast<long long>(std::size(a[0][0])) - 1 : -1;
        } else if constexpr (sizeof...(I) == 3) {
            x2 = v[0] - 1; y2 = v[1] - 1; z2 = v[2] - 1;
        } else {
            x1 = v[0]; x2 = v[1]; y1 = v[2]; y2 = v[3]; z1 = v[4]; z2 = v[5];
        }
        const std::string name = first_name(site.names);
        Context ctx;
        write_prefix(ctx, site.line, site.func);
        ctx.write(name + "  x " + range_str(x1, x2) + "  rows " + range_str(y1, y2) + "  cols " + range_str(z1, z2) + "\n");
        for (long long i = x1; i <= x2; ++i) {
            ctx.write(name + "[" + std::to_string(i) + "]\n");
            mat2_block(ctx.buf, a[i], y1, y2, z1, z2);
        }
        emit(ctx);
    }
};

// ───────────── Timing / memory ─────────────

using Clock = std::chrono::steady_clock;

inline std::string ms_str(Clock::time_point from) {
    double ms = std::chrono::duration<double, std::milli>(Clock::now() - from).count();
    std::ostringstream out;
    out << std::fixed << std::setprecision(3) << ms << " ms";
    return out.str();
}

inline Clock::time_point tic_time = Clock::now();  // Initialized when the program starts.

inline void tic() { tic_time = Clock::now(); }

inline void toc(int line, const char* label) {
    Context ctx;
    ctx.write("[TOC L" + std::to_string(line) + "] ");
    if (*label) { ctx.write(label); ctx.write(": "); }
    ctx.write(ms_str(tic_time));
    ctx.put('\n');
    emit(ctx);
}

struct Timer {
    const char* func;
    const char* label;
    Clock::time_point start;

    Timer(const char* f, const char* l) : func(f), label(l), start(Clock::now()) {}
    Timer(const Timer&) = delete;
    Timer& operator=(const Timer&) = delete;

    ~Timer() {
        Context ctx;
        ctx.write("[TIMER] ");
        if (*label) { ctx.write(label); ctx.write(" "); }
        ctx.write(std::string("(") + func + "): " + ms_str(start) + "\n");
        emit(ctx);
    }
};

inline std::string mb_str(long long kb) {
    if (kb < 0) return "?";
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << kb / 1024.0 << " MB";
    return out.str();
}

inline void memory(int line, const char* func, const char* label) {
    long long rss = -1, hwm = -1, vpeak = -1;
#if defined(__linux__)
    std::ifstream f("/proc/self/status");
    std::string s;
    while (std::getline(f, s)) {
        if (s.rfind("VmRSS:", 0) == 0) rss = std::atoll(s.c_str() + 6);
        else if (s.rfind("VmHWM:", 0) == 0) hwm = std::atoll(s.c_str() + 6);
        else if (s.rfind("VmPeak:", 0) == 0) vpeak = std::atoll(s.c_str() + 7);
    }
#endif
    Context ctx;
    write_prefix(ctx, line, func);
    ctx.write("[MEM] ");
    if (*label) { ctx.write(label); ctx.write(": "); }
    if (rss < 0) ctx.write("not supported on this platform");
    else ctx.write("rss " + mb_str(rss) + ", peak rss " + mb_str(hwm) + ", peak virtual " + mb_str(vpeak));
    ctx.put('\n');
    emit(ctx);
}

// ───────────── Recursion tracing ─────────────

inline std::size_t& trace_depth_ref() {
    static thread_local std::size_t value = 0;
    return value;
}

inline void indent(Context& ctx, std::size_t level) { ctx.buf.append(level * 2, ' '); }

struct TraceScope {
    const char* func;
    const char* names;
    std::size_t level;

    TraceScope(const char* f, const char* n) : func(f), names(n), level(trace_depth_ref()++) {}
    TraceScope(const TraceScope&) = delete;
    TraceScope& operator=(const TraceScope&) = delete;

    template<class... T>
    void enter(const T&... values) const {
        Context ctx;
        indent(ctx, level);
        ctx.write(func);
        ctx.put('(');
        print_named(ctx, names, values...);
        ctx.write(") {\n");
        emit(ctx);
    }

    void ret() const {
        Context ctx;
        indent(ctx, level + 1);
        ctx.write("return\n");
        emit(ctx);
    }

    template<class T>
    T&& ret(T&& value) const {
        Context ctx;
        indent(ctx, level + 1);
        ctx.write("return ");
        print(ctx, value);
        ctx.put('\n');
        emit(ctx);
        return std::forward<T>(value);
    }

    ~TraceScope() {
        --trace_depth_ref();
        Context ctx;
        indent(ctx, level);
        ctx.write("}\n");
        emit(ctx);
    }
};

}  // namespace debug_detail

// ───────────── Macros ─────────────

#define DEBUG_DETAIL_CAT2(a, b) a##b
#define DEBUG_DETAIL_CAT(a, b) DEBUG_DETAIL_CAT2(a, b)

#define debug(...) ::debug_detail::Site{__FILE__, __LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__)

#define debug_if(cond, ...) \
    do { if (cond) ::debug_detail::Site{__FILE__, __LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__); } while (0)

#define debug_limit(k, ...) \
    do { \
        static long long zz_debug_count = 0; \
        if (zz_debug_count < static_cast<long long>(k)) { \
            ++zz_debug_count; \
            ::debug_detail::Site{__FILE__, __LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__); \
        } else if (zz_debug_count == static_cast<long long>(k)) { \
            ++zz_debug_count; \
            std::cerr << "[L" << __LINE__ << " " << __func__ << "] debug_limit(" << (k) << "): further output suppressed\n"; \
        } \
    } while (0)

#define debug_once(...) \
    do { \
        static bool zz_debug_done = false; \
        if (!zz_debug_done) { \
            zz_debug_done = true; \
            ::debug_detail::Site{__FILE__, __LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__); \
        } \
    } while (0)

#define ensure(cond, ...) \
    do { if (!(cond)) ::debug_detail::EnsureCall{{__FILE__, __LINE__, __func__, #__VA_ARGS__}, #cond}(__VA_ARGS__); } while (0)

#define debug2(...) ::debug_detail::Mat2Call{{__FILE__, __LINE__, __func__, #__VA_ARGS__}}(__VA_ARGS__)
#define debug3(...) ::debug_detail::Mat3Call{{__FILE__, __LINE__, __func__, #__VA_ARGS__}}(__VA_ARGS__)

#define TRACE(...) \
    ::debug_detail::TraceScope zz_trace_scope(__func__, #__VA_ARGS__); \
    zz_trace_scope.enter(__VA_ARGS__)
#define trace_return(...) return zz_trace_scope.ret(__VA_ARGS__)
#define TRACE_DEPTH() (::debug_detail::trace_depth_ref())

#define TIMER(...) ::debug_detail::Timer DEBUG_DETAIL_CAT(zz_debug_timer_, __COUNTER__)(__func__, "" __VA_ARGS__)
#define TIC() ::debug_detail::tic()
#define TOC(...) ::debug_detail::toc(__LINE__, "" __VA_ARGS__)
#define MEM_USAGE(...) ::debug_detail::memory(__LINE__, __func__, "" __VA_ARGS__)

// ───────────── DEBUG_STRUCT ─────────────

#define DEBUG_DETAIL_NARG_IMPL(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, N, ...) N
#define DEBUG_DETAIL_NARG(...) \
    DEBUG_DETAIL_NARG_IMPL(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)

#define DEBUG_DETAIL_FE_1(M, A, B, C, X) M(A, B, C, X)
#define DEBUG_DETAIL_FE_2(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_1(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_3(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_2(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_4(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_3(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_5(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_4(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_6(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_5(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_7(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_6(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_8(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_7(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_9(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_8(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_10(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_9(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_11(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_10(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_12(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_11(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_13(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_12(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_14(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_13(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_15(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_14(M, A, B, C, __VA_ARGS__)
#define DEBUG_DETAIL_FE_16(M, A, B, C, X, ...) M(A, B, C, X) DEBUG_DETAIL_FE_15(M, A, B, C, __VA_ARGS__)

#define DEBUG_DETAIL_FOR_EACH(M, A, B, C, ...) \
    DEBUG_DETAIL_CAT(DEBUG_DETAIL_FE_, DEBUG_DETAIL_NARG(__VA_ARGS__))(M, A, B, C, __VA_ARGS__)

#define DEBUG_DETAIL_PRINT_MEMBER(CTX, VALUE, FIRST, MEMBER) \
    do { \
        if (!(FIRST)) (CTX).write(", "); \
        (FIRST) = false; \
        (CTX).write(#MEMBER ": "); \
        ::debug_detail::print((CTX), (VALUE).MEMBER); \
    } while (false);

#define DEBUG_STRUCT(TYPE, ...) \
    template<> struct debug_detail::StructPrinter<TYPE> { \
        static constexpr bool enabled = true; \
        static void print(::debug_detail::Context& zz_ctx, const TYPE& zz_value) { \
            zz_ctx.put('{'); \
            bool zz_first = true; \
            DEBUG_DETAIL_FOR_EACH(DEBUG_DETAIL_PRINT_MEMBER, zz_ctx, zz_value, zz_first, __VA_ARGS__) \
            zz_ctx.put('}'); \
        } \
    };

#endif  // LOCAL

#endif  // ZZ_DEBUG_HPP
