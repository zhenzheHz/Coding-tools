// debug.hpp — Competitive programming debugging utilities (single-file, C++17).
//
// Enable by compiling with -DLOCAL. Without it, every macro is a no-op and can stay in submitted code.
// Include <bits/stdc++.h> first. Recommended local build:
//   g++ -std=c++17 -DLOCAL -D_GLIBCXX_DEBUG -fsanitize=address,undefined a.cpp
//
// ── Variables ──────────────────────────────────────────
//   debug(a, b, c);              [L12 solve] a = 1, b = {1,2,3}, c = {{1,2},{3,4}}
//   debug_limit(k, a, b);        Print at most k times for this line (useful inside loops).
//   Containers longer than 50 items show only the first 20 and last 10:  {0,1,...,19,...70 more...,90,...,99}
//   Change the limit with #define DEBUG_MAX_ELEMS 100 before the include (0 = never shorten).
//   debug_if(cond, a, b);        Print only when cond is true.
//   debug_range(a, l, r);        a[2..5] = {3,1,4,1}     Closed range of a container, C array or pointer.
//   debug_arr(a, n);             Same as debug_range(a, 0, n - 1): the used part of a global array.
//   debug_bin(mask);             mask = 0b101 (5)        debug_bin(mask, n) pads to n bits.
//
// ── 2D / 3D grids (with row and column indices and aligned values) ──
//   debug2(g);                   Infer the size; rows may have different lengths (e.g. adjacency lists).
//   debug2(g, n, m);             Print rows 0..n-1 and columns 0..m-1.
//   debug2(g, r1, r2, c1, c2);   Print the closed range [r1,r2] x [c1,c2] (use this for 1-based grids).
//   debug3(a);  debug3(a, x, y, z);  debug3(a, x1, x2, y1, y2, z1, z2);   Print one layer at a time.
//   Grid chars are unquoted and bools are printed as 1/0. Out-of-range cells are left blank.
//
// ── Recursion tracing ──────────────────────────────────
//   int fib(int n) {
//       TRACE(n);                          // First line of the function.
//       if (n < 2) TRACE_RET(n);           // Same as `return n;`, but the value is shown in the trace.
//       TRACE_RET(fib(n-1) + fib(n-2));    // Use TRACE_RET() in void functions (or just let them end).
//   }
//   Output of fib(3):
//     ┌ fib(n = 3)
//     │ ┌ fib(n = 2)
//     │ │ fib(n = 1) → 1                 A call without nested calls fits on one line.
//     │ │ fib(n = 0) → 0
//     │ └ fib(n = 2) → 1                 The closing line repeats the call and shows its result.
//     │ fib(n = 1) → 1
//     └ fib(n = 3) → 2
//   debug() inside a traced function is indented to match. TRACE_DEPTH() returns the current depth.
//
// ── Assertions and timing ──────────────────────────────
//   debug_assert(i < n, i, n);   If the condition is false, print it and the listed values, then abort.
//   debug_time();                [L30 main] time = 12.345 ms (+1.200 ms)   Since start / since the last debug_time().
//
// ── Custom structs ─────────────────────────────────────
//   struct Edge { int u, v; long long w; };
//   DEBUG_STRUCT(Edge, u, v, w)  // Global scope, after the struct and before its first debug call; up to 16 fields.
//   Types with operator<< (such as modint) do not need registration.
//   zzlib's data structures (fenwick_tree, heap, disjoint_set, ...) print through debug_zzlib.hpp,
//   which this file includes itself. Specialize debug_detail::Printer<T> to add any other type.
//
// All output goes to stderr. Line prefixes are colored when stderr is a terminal; rr passes -DDEBUG_COLOR=1
// when its own output is a terminal. Set NO_COLOR=1, or define DEBUG_COLOR 0 / 1, to override.

#ifndef ZZ_DEBUG_HPP
#define ZZ_DEBUG_HPP

#ifndef LOCAL

#define debug(...) ((void)0)
#define debug_limit(...) ((void)0)
#define debug2(...) ((void)0)
#define debug3(...) ((void)0)
#define DEBUG_STRUCT(...)
#define TRACE(...)
#define TRACE_RET(...) return __VA_ARGS__
#define TRACE_DEPTH() 0
#define debug_assert(...) ((void)0)
#define debug_time() ((void)0)
#define debug_if(...) ((void)0)
#define debug_range(...) ((void)0)
#define debug_arr(...) ((void)0)
#define debug_bin(...) ((void)0)

#else

#pragma push_macro("int")
#undef int
#if defined(_WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif
#pragma pop_macro("int")

#ifndef DEBUG_PRECISION
#define DEBUG_PRECISION 12  // Significant digits for floating-point values.
#endif

#ifndef DEBUG_MAX_ELEMS
#define DEBUG_MAX_ELEMS 50  // Longer containers are shortened to their first and last items; 0 = never shorten.
#endif

// Compile the printing helpers without optimization: they run rarely, and at -O2 they made every
// debug() call add about 0.4 s to the build. The solution itself is still compiled with -O2.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O0")
#endif

namespace debug_detail {

// ───────────── Output ─────────────

inline bool use_color() {
#ifdef DEBUG_COLOR
    return DEBUG_COLOR;
#else
    static const bool on = [] {
        if (std::getenv("NO_COLOR")) return false;
#if defined(_WIN32)
        return _isatty(_fileno(stderr)) != 0;
#else
        return isatty(STDERR_FILENO) != 0;
#endif
    }();
    return on;
#endif
}

inline const char* color(const char* code) { return use_color() ? code : ""; }
inline const char* CYAN() { return color("\033[36m"); }
inline const char* GREEN() { return color("\033[32m"); }
inline const char* DIM() { return color("\033[2m"); }
inline const char* RESET() { return color("\033[0m"); }

struct Context {
    std::string buf;
    void put(char c) { buf.push_back(c); }
    void write(const char* s) { buf += s; }
    void write(const std::string& s) { buf += s; }
};

inline void emit(const std::string& s) {
    std::cerr.write(s.data(), static_cast<std::streamsize>(s.size()));
    std::cerr.flush();
}

inline void write_prefix(Context& ctx, int line, const char* func) {
    ctx.write(CYAN());
    ctx.write("[L");
    ctx.write(std::to_string(line));
    ctx.put(' ');
    ctx.write(func);
    ctx.put(']');
    ctx.write(RESET());
    ctx.put(' ');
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

template<class T, class = void> struct has_size : std::false_type {};
template<class T> struct has_size<T, std::void_t<decltype(std::size(std::declval<const T&>()))>> : std::true_type {};

// Extension point. Specialize Printer<T> with `enabled = true` and a static
// print(Context&, const T&) to teach debug a type; it wins over every generic rule below.
// DEBUG_STRUCT generates one, and debug_zzlib.hpp adds them for the zzlib data structures.
template<class T> struct Printer { static constexpr bool enabled = false; };
template<class T> struct has_printer : std::bool_constant<Printer<T>::enabled> {};

template<class T> struct always_false : std::false_type {};

template<class T>
void print(Context& ctx, const T& value);

// ───────────── Basic types ─────────────

inline void print_uint128(Context& ctx, __uint128_t value) {
    if (value == 0) { ctx.put('0'); return; }
    char buffer[48];
    std::size_t n = 0;
    while (value) { buffer[n++] = static_cast<char>('0' + static_cast<unsigned>(value % 10)); value /= 10; }
    while (n) ctx.put(buffer[--n]);
}

inline void print_int128(Context& ctx, __int128_t value) {
    if (value < 0) {
        ctx.put('-');
        print_uint128(ctx, static_cast<__uint128_t>(-(value + 1)) + 1);
    } else {
        print_uint128(ctx, static_cast<__uint128_t>(value));
    }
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

// Containers longer than DEBUG_MAX_ELEMS (default 50) keep only their first 20 and last 10 items:
// {0,1,...,19,...70 more...,90,...,99}. Each nesting level is truncated separately.
// How many items of a sequence of n to show at the front and back, and whether the middle is cut.
struct Cut {
    long long head, tail;
    bool cut;
};

inline Cut cut_sizes(long long n) {
    const long long limit = DEBUG_MAX_ELEMS;
    const bool cut = limit > 0 && n > limit;
    // Show 40% at the front and 20% at the back, so a cut always hides more than it costs.
    return {cut ? std::max(1LL, limit * 2 / 5) : n, cut ? limit / 5 : 0, cut};
}

// Prints {f(0),f(1),...,f(n-1)} with the same cut as containers; f is called only for shown items.
template<class F>
void print_indexed(Context& ctx, long long n, F&& f) {
    const Cut c = cut_sizes(n);
    ctx.put('{');
    for (long long i = 0; i < c.head; ++i) {
        if (i) ctx.put(',');
        print(ctx, f(i));
    }
    if (c.cut) {
        ctx.write(",...");
        ctx.write(std::to_string(n - c.head - c.tail));
        ctx.write(" more...");
        for (long long i = n - c.tail; i < n; ++i) {
            ctx.put(',');
            print(ctx, f(i));
        }
    }
    ctx.put('}');
}

template<class T>
void print_range(Context& ctx, const T& value) {
    auto print_item = [&](const auto& item) {
        if constexpr (is_map<T>::value) {
            print(ctx, item.first);
            ctx.write(": ");
            print(ctx, item.second);
        } else {
            print(ctx, item);
        }
    };
    const auto first = std::begin(value), last = std::end(value);
    const long long n = static_cast<long long>(std::distance(first, last));
    const auto [head, tail, cut] = cut_sizes(n);

    ctx.put('{');
    auto it = first;
    for (long long i = 0; i < head; ++i, ++it) {
        if (i) ctx.put(',');
        print_item(*it);
    }
    if (cut) {
        ctx.write(",...");
        ctx.write(std::to_string(n - head - tail));
        ctx.write(" more...");
        std::advance(it, n - head - tail);
        for (; it != last; ++it) {
            ctx.put(',');
            print_item(*it);
        }
    }
    ctx.put('}');
}

template<class T>
void print_queue(Context& ctx, T q) {  // Prints items from front to back.
    std::vector<typename T::value_type> items;
    while (!q.empty()) { items.push_back(q.front()); q.pop(); }
    print_range(ctx, items);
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
    std::vector<typename T::value_type> items;
    while (!q.empty()) { items.push_back(q.top()); q.pop(); }
    print_range(ctx, items);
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
    } else if constexpr (has_printer<U>::value) {
        Printer<U>::print(ctx, value);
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
                      "debug.hpp: cannot print this type; add DEBUG_STRUCT(Type, fields...) after the struct, or define operator<<");
    }
}

// ───────────── Variable names ─────────────

inline std::string trim(const std::string& s) {
    std::size_t l = 0, r = s.size();
    while (l < r && std::isspace(static_cast<unsigned char>(s[l]))) ++l;
    while (r > l && std::isspace(static_cast<unsigned char>(s[r - 1]))) --r;
    return s.substr(l, r - l);
}

// True when the ' about to be appended to cur is a digit separator, as in 1'000'000.
inline bool is_digit_separator(const std::string& cur) {
    std::size_t k = cur.size();
    while (k > 0 && (std::isalnum(static_cast<unsigned char>(cur[k - 1])) || cur[k - 1] == '\'' || cur[k - 1] == '.')) --k;
    return k < cur.size() && std::isdigit(static_cast<unsigned char>(cur[k]));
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
        if (c == '"' || (c == '\'' && !is_digit_separator(cur))) { quote = c; cur += c; continue; }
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

// Print "a = 1, b = {1,2}". If the name and value counts differ (a template comma such as
// pair<int, int>{1, 2}), fall back to "[names] = 1, {1,2}".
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

// ───────────── Recursion tracing ─────────────

inline std::string guides(std::size_t depth) {
    if (depth == 0) return {};
    std::string s = DIM();
    for (std::size_t i = 0; i < depth; ++i) s += "│ ";
    s += RESET();
    return s;
}

struct TraceScope;
inline std::vector<TraceScope*>& trace_stack() {
    static std::vector<TraceScope*> stack;
    return stack;
}

struct TraceScope {
    const char* func;
    const char* names;
    std::size_t depth;
    std::string call;    // "fib(n = 3)"
    std::string result;  // Set by TRACE_RET(value).
    bool has_result = false;
    bool opened = false;  // The "┌ call" line has been printed because something was printed inside it.

    TraceScope(const char* f, const char* n);
    TraceScope(const TraceScope&) = delete;
    TraceScope& operator=(const TraceScope&) = delete;

    template<class... T>
    void enter(const T&... values) {
        Context ctx;
        ctx.write(func);
        ctx.put('(');
        print_named(ctx, names, values...);
        ctx.put(')');
        call = std::move(ctx.buf);
    }

    void open() {
        opened = true;
        emit(guides(depth) + DIM() + "┌ " + RESET() + call + "\n");
    }

    void ret() const {}

    template<class T>
    T&& ret(T&& value) {
        Context ctx;
        print(ctx, value);
        result = std::move(ctx.buf);
        has_result = true;
        return std::forward<T>(value);
    }

    ~TraceScope();
};

// Print the "┌ call" line of every traced call that has not shown it yet.
inline void open_pending_traces() {
    for (TraceScope* t : trace_stack())
        if (!t->opened) t->open();
}

inline TraceScope::TraceScope(const char* f, const char* n) : func(f), names(n), depth(trace_stack().size()) {
    open_pending_traces();
    trace_stack().push_back(this);
}

inline TraceScope::~TraceScope() {
    trace_stack().pop_back();
    std::string line = guides(depth);
    if (opened) line += std::string(DIM()) + "└ " + RESET();
    line += call;
    if (has_result) line += std::string(GREEN()) + " → " + result + RESET();
    line += '\n';
    emit(line);
}

// Emit multi-line text, indented to the current trace depth.
inline void emit_indented(const std::string& text) {
    open_pending_traces();
    const std::size_t depth = trace_stack().size();
    if (depth == 0) { emit(text); return; }
    const std::string g = guides(depth);
    std::string out;
    bool line_start = true;
    for (char c : text) {
        if (line_start) out += g;
        out += c;
        line_start = c == '\n';
    }
    emit(out);
}

// ───────────── debug / debug_limit ─────────────

struct Site {
    int line;
    const char* func;
    const char* names;

    template<class... T>
    void operator()(const T&... values) const {
        Context ctx;
        write_prefix(ctx, line, func);
        print_named(ctx, names, values...);
        ctx.put('\n');
        emit_indented(ctx.buf);
    }

    void suppressed(long long k) const {
        Context ctx;
        write_prefix(ctx, line, func);
        ctx.write("debug_limit(" + std::to_string(k) + ") reached; further output from this line is hidden\n");
        emit_indented(ctx.buf);
    }
};

// ───────────── debug2 / debug3 ─────────────

constexpr long long UNKNOWN_SIZE = std::numeric_limits<long long>::max();

template<class T>
long long size_of(const T& a) {
    if constexpr (has_size<T>::value) return static_cast<long long>(std::size(a));
    else return UNKNOWN_SIZE;  // e.g. raw pointers: trust the given range.
}

template<class A>
long long size_of_rows(const A& a) {  // Longest row; rows may have different lengths.
    long long best = 0;
    for (long long i = 0; i < size_of(a); ++i) best = std::max(best, size_of(a[i]));
    return best;
}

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

// Closed range [r1,r2] x [c1,c2]; cells outside the actual container are left blank.
template<class A>
void mat2_block(std::string& out, const A& a, long long r1, long long r2, long long c1, long long c2) {
    if (r2 < r1 || c2 < c1) { out += "  (empty)\n"; return; }
    const std::size_t R = static_cast<std::size_t>(r2 - r1 + 1), C = static_cast<std::size_t>(c2 - c1 + 1);
    std::vector<std::string> cell(R * C);
    std::vector<std::size_t> w(C);
    for (std::size_t j = 0; j < C; ++j) w[j] = std::to_string(c1 + static_cast<long long>(j)).size();
    const long long rows = size_of(a);
    for (std::size_t i = 0; i < R; ++i) {
        const long long r = r1 + static_cast<long long>(i);
        if (r < 0 || r >= rows) continue;
        const auto& row = a[r];
        const long long cols = size_of(row);
        for (std::size_t j = 0; j < C; ++j) {
            const long long c = c1 + static_cast<long long>(j);
            if (c < 0 || c >= cols) continue;
            Context ctx;
            print_cell(ctx, row[c]);
            w[j] = std::max(w[j], ctx.buf.size());
            cell[i * C + j] = std::move(ctx.buf);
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
        while (!out.empty() && out.back() == ' ') out.pop_back();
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
                      "usage: debug2(g) / debug2(g, rows, cols) / debug2(g, r1, r2, c1, c2)");
        const long long v[] = {static_cast<long long>(idx)..., 0};
        (void)v;
        long long r1 = 0, r2 = -1, c1 = 0, c2 = -1;
        if constexpr (sizeof...(I) == 0) {
            static_assert(has_size<A>::value, "debug2(g): size unknown; pass it as debug2(g, rows, cols)");
            r2 = size_of(a) - 1;
            c2 = size_of_rows(a) - 1;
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
        emit_indented(ctx.buf);
    }
};

struct Mat3Call {
    Site site;

    template<class A, class... I>
    void operator()(const A& a, const I&... idx) const {
        static_assert(sizeof...(I) == 0 || sizeof...(I) == 3 || sizeof...(I) == 6,
                      "usage: debug3(a) / debug3(a, x, y, z) / debug3(a, x1, x2, y1, y2, z1, z2)");
        const long long v[] = {static_cast<long long>(idx)..., 0};
        (void)v;
        long long x1 = 0, x2 = -1, y1 = 0, y2 = -1, z1 = 0, z2 = -1;
        if constexpr (sizeof...(I) == 0) {
            static_assert(has_size<A>::value, "debug3(a): size unknown; pass it as debug3(a, x, y, z)");
            x2 = size_of(a) - 1;
            for (long long i = 0; i <= x2; ++i) {
                y2 = std::max(y2, size_of(a[i]) - 1);
                z2 = std::max(z2, size_of_rows(a[i]) - 1);
            }
        } else if constexpr (sizeof...(I) == 3) {
            x2 = v[0] - 1; y2 = v[1] - 1; z2 = v[2] - 1;
        } else {
            x1 = v[0]; x2 = v[1]; y1 = v[2]; y2 = v[3]; z1 = v[4]; z2 = v[5];
        }
        const std::string name = first_name(site.names);
        Context ctx;
        write_prefix(ctx, site.line, site.func);
        ctx.write(name + "  x " + range_str(x1, x2) + "  rows " + range_str(y1, y2) + "  cols " + range_str(z1, z2) + "\n");
        const long long layers = size_of(a);
        for (long long i = x1; i <= x2; ++i) {
            ctx.write(name + "[" + std::to_string(i) + "]\n");
            if (i < 0 || i >= layers) ctx.write("  (out of range)\n");
            else mat2_block(ctx.buf, a[i], y1, y2, z1, z2);
        }
        emit_indented(ctx.buf);
    }
};

// ───────────── debug_assert / debug_time ─────────────

struct AssertSite {
    int line;
    const char* func;
    const char* names;  // "condition, value1, value2"

    template<class... T>
    void operator()(bool ok, const T&... values) const {
        if (ok) return;
        const std::vector<std::string> v = split_names(names);
        Context ctx;
        write_prefix(ctx, line, func);
        ctx.write(color("\033[31m"));
        ctx.write("debug_assert(" + (v.empty() ? std::string() : v[0]) + ") failed");
        ctx.write(RESET());
        if constexpr (sizeof...(T) > 0) {
            std::string rest;
            for (std::size_t i = 1; i < v.size(); ++i) rest += (i > 1 ? ", " : "") + v[i];
            ctx.write(": ");
            print_named(ctx, rest.c_str(), values...);
        }
        ctx.put('\n');
        emit_indented(ctx.buf);
        std::abort();
    }
};

// ───────────── debug_range / debug_bin ─────────────

// Non-owning view of a[lo..hi], so rows of a 2D C array are printed without copying.
template<class A>
struct IndexView {
    const A* a;
    long long lo, hi;

    struct iterator {
        using iterator_category = std::random_access_iterator_tag;
        using difference_type = long long;
        using reference = decltype(std::declval<const A&>()[0]);
        using value_type = std::remove_cv_t<std::remove_reference_t<reference>>;
        using pointer = void;
        const A* a;
        long long i;
        reference operator*() const { return (*a)[i]; }
        iterator& operator++() { ++i; return *this; }
        iterator& operator--() { --i; return *this; }
        iterator& operator+=(long long k) { i += k; return *this; }
        long long operator-(const iterator& o) const { return i - o.i; }
        bool operator==(const iterator& o) const { return i == o.i; }
        bool operator!=(const iterator& o) const { return i != o.i; }
    };

    iterator begin() const { return {a, lo}; }
    iterator end() const { return {a, hi + 1}; }
};

// Print a[l..r] (closed). Works for containers, C arrays and pointers; the part outside
// a known size is skipped and reported.
struct RangeSite {
    Site site;

    template<class A>
    void operator()(const A& a, long long l, long long r) const {
        const long long n = size_of(a);
        const long long lo = std::max(l, 0LL), hi = std::min(r, n - 1);
        Context ctx;
        write_prefix(ctx, site.line, site.func);
        ctx.write(first_name(site.names));
        ctx.write(range_str(l, r));
        ctx.write(" = ");
        print(ctx, IndexView<A>{&a, lo, std::max(hi, lo - 1)});
        if (lo != l || hi != r) {
            ctx.write(DIM());
            ctx.write("  (size " + std::to_string(n) + ", printed " + range_str(lo, hi) + ")");
            ctx.write(RESET());
        }
        ctx.put('\n');
        emit_indented(ctx.buf);
    }
};

// Print an integer as bits, most significant first: mask = 0b00101 (5).
// Without a width, leading zeros are dropped (negative values show every bit of the type).
struct BinSite {
    Site site;

    template<class T>
    void operator()(const T& value, int width = -1) const {
        static_assert(std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>,
                      "debug_bin: integer types only");
        using U = std::conditional_t<(sizeof(T) > 8), __uint128_t, unsigned long long>;
        const int bits = static_cast<int>(sizeof(T) * 8);
        const U x = static_cast<U>(value) & (bits >= static_cast<int>(sizeof(U) * 8) ? ~U(0) : (U(1) << bits) - 1);
        if (width < 0) {
            width = 1;
            for (int i = bits - 1; i > 0; --i) if ((x >> i) & 1) { width = i + 1; break; }
        }
        Context ctx;
        write_prefix(ctx, site.line, site.func);
        ctx.write(first_name(site.names));
        ctx.write(" = 0b");
        for (int i = width - 1; i >= 0; --i) ctx.put(i < bits && ((x >> i) & 1) ? '1' : '0');
        ctx.write(" (");
        print(ctx, value);
        ctx.write(")\n");
        emit_indented(ctx.buf);
    }
};

inline const std::chrono::steady_clock::time_point program_start = std::chrono::steady_clock::now();

inline void time_site(int line, const char* func) {
    static std::chrono::steady_clock::time_point last = program_start;
    const auto now = std::chrono::steady_clock::now();
    const double total = std::chrono::duration<double, std::milli>(now - program_start).count();
    const double delta = std::chrono::duration<double, std::milli>(now - last).count();
    last = now;
    char text[96];
    std::snprintf(text, sizeof(text), "time = %.3f ms (+%.3f ms)\n", total, delta);
    Context ctx;
    write_prefix(ctx, line, func);
    ctx.write(text);
    emit_indented(ctx.buf);
}

}  // namespace debug_detail

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif

// ───────────── Macros ─────────────

#define debug(...) ::debug_detail::Site{__LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__)

#define debug_limit(k, ...) \
    do { \
        static long long zz_debug_count = 0; \
        const long long zz_debug_limit = static_cast<long long>(k); \
        const ::debug_detail::Site zz_debug_site{__LINE__, __func__, #__VA_ARGS__}; \
        if (zz_debug_count < zz_debug_limit) zz_debug_site(__VA_ARGS__); \
        else if (zz_debug_count == zz_debug_limit) zz_debug_site.suppressed(zz_debug_limit); \
        if (zz_debug_count <= zz_debug_limit) ++zz_debug_count; \
    } while (0)

#define debug_assert(...) ::debug_detail::AssertSite{__LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__)
#define debug_time() ::debug_detail::time_site(__LINE__, __func__)

#define debug_if(cond, ...) \
    do { if (cond) ::debug_detail::Site{__LINE__, __func__, #__VA_ARGS__}(__VA_ARGS__); } while (0)
#define debug_range(a, l, r) ::debug_detail::RangeSite{{__LINE__, __func__, #a}}(a, l, r)
#define debug_arr(a, n) ::debug_detail::RangeSite{{__LINE__, __func__, #a}}(a, 0, static_cast<long long>(n) - 1)
#define debug_bin(...) ::debug_detail::BinSite{{__LINE__, __func__, #__VA_ARGS__}}(__VA_ARGS__)

#define debug2(...) ::debug_detail::Mat2Call{{__LINE__, __func__, #__VA_ARGS__}}(__VA_ARGS__)
#define debug3(...) ::debug_detail::Mat3Call{{__LINE__, __func__, #__VA_ARGS__}}(__VA_ARGS__)

// The variable name doubles as the compiler error when TRACE_RET is used without TRACE.
#define TRACE(...) \
    ::debug_detail::TraceScope TRACE_RET_requires_TRACE_at_function_start(__func__, #__VA_ARGS__); \
    TRACE_RET_requires_TRACE_at_function_start.enter(__VA_ARGS__)
#define TRACE_RET(...) return TRACE_RET_requires_TRACE_at_function_start.ret(__VA_ARGS__)
#define TRACE_DEPTH() (::debug_detail::trace_stack().size())

// ───────────── DEBUG_STRUCT ─────────────

#define DEBUG_DETAIL_CAT2(a, b) a##b
#define DEBUG_DETAIL_CAT(a, b) DEBUG_DETAIL_CAT2(a, b)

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
    template<> struct debug_detail::Printer<TYPE> { \
        static constexpr bool enabled = true; \
        static void print(::debug_detail::Context& zz_ctx, const TYPE& zz_value) { \
            zz_ctx.put('{'); \
            bool zz_first = true; \
            DEBUG_DETAIL_FOR_EACH(DEBUG_DETAIL_PRINT_MEMBER, zz_ctx, zz_value, zz_first, __VA_ARGS__) \
            zz_ctx.put('}'); \
        } \
    };

// Printers for zzlib's own types live apart from the std ones above.
#include "debug_zzlib.hpp"

#endif  // LOCAL

#endif  // ZZ_DEBUG_HPP
