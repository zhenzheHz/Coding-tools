// debug_zzlib.hpp — debug() printers for zzlib's data structures.
//
// debug.hpp includes this file itself (only under LOCAL); there is no need to include it directly.
// debug.hpp knows only std types. This file teaches it zzlib's, through debug_detail::Printer.
//
// The zzlib templates are only declared here, never included, so the include order does not
// matter and a solution pays nothing for structures it does not use.
//
// Already printable without anything here:
//   Complex, modint, i128 / u128        operator<< or a built-in rule
//   ordered_set, treap, hash_map, matrix iterable
//
// Added here (sequences are shortened like std containers):
//   fenwick_tree, Segment_tree (kinds with get), monoid_tree   {a[0],a[1],...}
//   sparse_table                                                 {a[0],a[1],...}
//   heap                                                         pop order when copyable, else {top: x, size: n}
//   disjoint_set                                                 groups() when available, else {components: k}
//   binary_trie, veb_tree                                        stored values in ascending order
//   trie, monotonic_stack, other Segment_tree kinds              {size: n}

#ifndef ZZ_DEBUG_ZZLIB_HPP
#define ZZ_DEBUG_ZZLIB_HPP

#ifdef LOCAL

// Normally debug.hpp has already been read; this covers including this file on its own.
#include "debug.hpp"

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O0")
#endif

// Declarations only. Default template arguments stay with each header's own declaration.
namespace zzlib {
template<class T> class fenwick_tree;
template<class T, class Type> class Segment_tree;
template<class T, auto op, auto e> class monoid_tree;
template<class T, class Type> class sparse_table;
template<class T, class Type, class Group> class disjoint_set;
template<class T, class Type, class Compare> class heap;
template<class T> class binary_trie;
template<class T> class trie;
template<class T> class veb_tree;
template<class T> class monotonic_stack;
}  // namespace zzlib

namespace debug_detail {

namespace zz {

template<class C, class = void> struct has_size : std::false_type {};
template<class C> struct has_size<C, std::void_t<decltype(std::declval<const C&>().size())>> : std::true_type {};

// get() is not const on every kind (zkw and beats push lazy tags), so it is probed on C&.
template<class C, class = void> struct has_get : std::false_type {};
template<class C> struct has_get<C, std::void_t<decltype(std::declval<C&>().get(0))>> : std::true_type {};

template<class C, class = void> struct has_query : std::false_type {};
template<class C> struct has_query<C, std::void_t<decltype(std::declval<const C&>().query(std::size_t(0), std::size_t(0)))>> : std::true_type {};

template<class C, class = void> struct has_groups : std::false_type {};
template<class C> struct has_groups<C, std::void_t<decltype(std::declval<C&>().groups())>> : std::true_type {};

template<class C, class = void> struct has_components : std::false_type {};
template<class C> struct has_components<C, std::void_t<decltype(std::declval<const C&>().components())>> : std::true_type {};

// Printing must not change what the program sees, but reading through a non-const accessor
// (lazy propagation, path compression) only reshapes internals, so it is allowed here.
template<class C>
C& unconst(const C& c) { return const_cast<C&>(c); }

template<class C>
void print_size(Context& ctx, const C& c) {
    ctx.write("{size: ");
    print(ctx, static_cast<long long>(c.size()));
    ctx.put('}');
}

// a[0..size-1] through get(i); a size-only summary for kinds without get.
template<class C>
void print_by_get(Context& ctx, const C& c) {
    if constexpr (has_get<C>::value && has_size<C>::value) {
        print_indexed(ctx, static_cast<long long>(c.size()), [&](long long i) { return unconst(c).get(static_cast<int>(i)); });
    } else if constexpr (has_size<C>::value) {
        print_size(ctx, c);
    } else {
        ctx.write("{...}");
    }
}

}  // namespace zz

template<class T>
struct Printer<zzlib::fenwick_tree<T>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::fenwick_tree<T>& c) { zz::print_by_get(ctx, c); }
};

template<class T, class Type>
struct Printer<zzlib::Segment_tree<T, Type>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::Segment_tree<T, Type>& c) { zz::print_by_get(ctx, c); }
};

template<class T, auto op, auto e>
struct Printer<zzlib::monoid_tree<T, op, e>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::monoid_tree<T, op, e>& c) { zz::print_by_get(ctx, c); }
};

template<class T, class Type>
struct Printer<zzlib::sparse_table<T, Type>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::sparse_table<T, Type>& c) {
        print_indexed(ctx, static_cast<long long>(c.size()), [&](long long i) {
            const auto k = static_cast<std::size_t>(i);
            if constexpr (zz::has_query<zzlib::sparse_table<T, Type>>::value) return c.query(k, k);
            else return c.query_min(k, k);  // RMQ answers through query_min / query_max
        });
    }
};

template<class T, class Type, class Compare>
struct Printer<zzlib::heap<T, Type, Compare>> {
    static constexpr bool enabled = true;
    using H = zzlib::heap<T, Type, Compare>;
    static void print(Context& ctx, const H& h) {
        if constexpr (std::is_copy_constructible_v<H>) {
            H copy = h;  // Items in pop order, starting at the top.
            std::vector<T> items;
            items.reserve(static_cast<std::size_t>(copy.size()));
            while (!copy.empty()) { items.push_back(copy.top()); copy.pop(); }
            print_range(ctx, items);
        } else if (h.empty()) {
            ctx.write("{}");
        } else {
            ctx.write("{top: ");
            ::debug_detail::print(ctx, h.top());
            ctx.write(", size: ");
            ::debug_detail::print(ctx, static_cast<long long>(h.size()));
            ctx.put('}');
        }
    }
};

template<class T, class Type, class Group>
struct Printer<zzlib::disjoint_set<T, Type, Group>> {
    static constexpr bool enabled = true;
    using D = zzlib::disjoint_set<T, Type, Group>;
    static void print(Context& ctx, const D& d) {
        if constexpr (zz::has_groups<D>::value) {
            ::debug_detail::print(ctx, zz::unconst(d).groups());
        } else {
            ctx.write("{components: ");
            if constexpr (zz::has_components<D>::value) ::debug_detail::print(ctx, static_cast<long long>(d.components()));
            else ::debug_detail::print(ctx, static_cast<long long>(d.size()));
            ctx.put('}');
        }
    }
};

template<class T>
struct Printer<zzlib::binary_trie<T>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::binary_trie<T>& t) {
        print_indexed(ctx, static_cast<long long>(t.size()), [&](long long k) { return t.kth(static_cast<decltype(t.size())>(k)); });
    }
};

template<class T>
struct Printer<zzlib::veb_tree<T>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::veb_tree<T>& v) {
        std::vector<T> items;
        items.reserve(static_cast<std::size_t>(v.size()));
        const auto last = v.max();
        for (auto x = v.min(); x; x = v.successor(static_cast<T>(*x + 1))) {
            items.push_back(*x);
            if (*x == *last) break;  // *x + 1 would leave the universe
        }
        print_range(ctx, items);
    }
};

template<class T>
struct Printer<zzlib::trie<T>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::trie<T>& t) { zz::print_size(ctx, t); }
};

template<class T>
struct Printer<zzlib::monotonic_stack<T>> {
    static constexpr bool enabled = true;
    static void print(Context& ctx, const zzlib::monotonic_stack<T>& s) { zz::print_size(ctx, s); }
};

}  // namespace debug_detail

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif

#endif  // LOCAL

#endif  // ZZ_DEBUG_ZZLIB_HPP
