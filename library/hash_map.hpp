#ifndef ZZ_LIBRARY_HASH_MAP_HPP
#define ZZ_LIBRARY_HASH_MAP_HPP

namespace zzlib {

namespace detail {

inline std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

inline std::uint64_t hash_seed() {
    static const std::uint64_t seed = [] {
        std::uint64_t x = std::chrono::steady_clock::now().time_since_epoch().count();
        try {
            std::random_device rd;
            x ^= static_cast<std::uint64_t>(rd()) << 32;
            x ^= static_cast<std::uint64_t>(rd());
        } catch (...) {}
        static int anchor;
        x ^= reinterpret_cast<std::uintptr_t>(&anchor);
        return splitmix64(x);
    }();
    return seed;
}

// Every container gets its own seed. With a shared seed, copying one map into
// another by iteration feeds keys in hash order, which can build long clusters.
inline std::uint64_t container_seed() {
    static std::uint64_t counter = 0;
    return splitmix64(hash_seed() + (++counter) * 0x9e3779b97f4a7c15ULL);
}

template<class T>
struct dependent_false : std::false_type {};

template<class T, class = void>
struct has_std_hash : std::false_type {};

template<class T>
struct has_std_hash<T, std::void_t<decltype(std::hash<T>{}(std::declval<const T&>()))>> : std::true_type {};

template<class T>
std::uint64_t hash_element(const T& x, std::uint64_t seed);

inline std::uint64_t hash_sequence_begin(std::uint64_t seed, std::size_t size) {
    return splitmix64(seed ^ static_cast<std::uint64_t>(size));
}

inline std::uint64_t hash_append(std::uint64_t h, std::uint64_t x) {
    return splitmix64(h + x);
}

template<class Tuple, std::size_t... I>
std::uint64_t hash_tuple(const Tuple& t, std::uint64_t seed, std::index_sequence<I...>) {
    std::uint64_t h = splitmix64(seed ^ sizeof...(I));
    ((h = hash_append(h, hash_element(std::get<I>(t), seed))), ...);
    return h;
}

}

template<class K, class Enable = void>
struct default_hash {
    std::uint64_t operator()(const K& key, std::uint64_t seed) const {
        if constexpr (detail::has_std_hash<K>::value) {
            return detail::splitmix64(static_cast<std::uint64_t>(std::hash<K>{}(key)) ^ seed);
        } else {
            static_assert(detail::dependent_false<K>::value, "No default hash available. Please provide a custom Hash.");
            return 0;
        }
    }
};

template<class K>
struct default_hash<K, std::enable_if_t<std::is_integral_v<K>>> {
    std::uint64_t operator()(K key, std::uint64_t seed) const {
        return detail::splitmix64(static_cast<std::uint64_t>(key) ^ seed);
    }
};

template<class K>
struct default_hash<K, std::enable_if_t<std::is_enum_v<K>>> {
    std::uint64_t operator()(K key, std::uint64_t seed) const {
        using U = std::underlying_type_t<K>;
        return detail::splitmix64(static_cast<std::uint64_t>(static_cast<U>(key)) ^ seed);
    }
};

// std::hash for strings is an unseeded Murmur variant with known
// seed-independent collisions, so strings always use this seeded hash.
template<>
struct default_hash<std::string_view> {
    // 128-bit multiply, folded: one multiply mixes 16 input bytes.
    static std::uint64_t mum(std::uint64_t a, std::uint64_t b) {
        const unsigned __int128 r = static_cast<unsigned __int128>(a) * b;
        return static_cast<std::uint64_t>(r) ^ static_cast<std::uint64_t>(r >> 64);
    }

    std::uint64_t operator()(std::string_view s, std::uint64_t seed) const {
        // Both multiplicands carry secret seed material, so an attacker cannot
        // force a zero factor (the classic weakness of multiply-mix hashes).
        const std::uint64_t k1 = seed ^ 0xa0761d6478bd642fULL;
        const std::uint64_t k2 = ((seed << 32) | (seed >> 32)) ^ 0xe7037ed1a0b428dbULL;
        const char* p = s.data();
        std::size_t n = s.size();
        std::uint64_t h = detail::splitmix64(seed ^ static_cast<std::uint64_t>(n));
        std::uint64_t a, b;
        for (; n > 16; p += 16, n -= 16) {
            std::memcpy(&a, p, 8);
            std::memcpy(&b, p + 8, 8);
            h = mum(a ^ k1 ^ h, b ^ k2);
        }
        a = b = 0;
        if (n > 8) {
            std::memcpy(&a, p, 8);
            std::memcpy(&b, p + 8, n - 8);
        } else {
            std::memcpy(&a, p, n);
        }
        h = mum(a ^ k1 ^ h, b ^ k2);
        return detail::splitmix64(h);
    }
};

template<>
struct default_hash<std::string> {
    std::uint64_t operator()(const std::string& s, std::uint64_t seed) const {
        return default_hash<std::string_view>{}(s, seed);
    }
};

template<class A, class B>
struct default_hash<std::pair<A, B>> {
    std::uint64_t operator()(const std::pair<A, B>& p, std::uint64_t seed) const {
        std::uint64_t h = detail::hash_sequence_begin(seed, 2);
        h = detail::hash_append(h, detail::hash_element(p.first, seed));
        h = detail::hash_append(h, detail::hash_element(p.second, seed));
        return h;
    }
};

template<class T>
struct default_hash<std::vector<T>> {
    std::uint64_t operator()(const std::vector<T>& v, std::uint64_t seed) const {
        std::uint64_t h = detail::hash_sequence_begin(seed, v.size());
        for (const auto& x : v) h = detail::hash_append(h, detail::hash_element(static_cast<T>(x), seed));
        return h;
    }
};

template<class T, std::size_t N>
struct default_hash<std::array<T, N>> {
    std::uint64_t operator()(const std::array<T, N>& a, std::uint64_t seed) const {
        std::uint64_t h = detail::hash_sequence_begin(seed, N);
        for (const auto& x : a) h = detail::hash_append(h, detail::hash_element(x, seed));
        return h;
    }
};

template<class... T>
struct default_hash<std::tuple<T...>> {
    std::uint64_t operator()(const std::tuple<T...>& t, std::uint64_t seed) const {
        return detail::hash_tuple(t, seed, std::index_sequence_for<T...>{});
    }
};

template<class T, class C, class A>
struct default_hash<std::set<T, C, A>> {
    std::uint64_t operator()(const std::set<T, C, A>& s, std::uint64_t seed) const {
        std::uint64_t h = detail::hash_sequence_begin(seed, s.size());
        for (const auto& x : s) h = detail::hash_append(h, detail::hash_element(x, seed));
        return h;
    }
};

template<class T, class C, class A>
struct default_hash<std::multiset<T, C, A>> {
    std::uint64_t operator()(const std::multiset<T, C, A>& s, std::uint64_t seed) const {
        std::uint64_t h = detail::hash_sequence_begin(seed, s.size());
        for (const auto& x : s) h = detail::hash_append(h, detail::hash_element(x, seed));
        return h;
    }
};

template<class T, class H, class E, class A>
struct default_hash<std::unordered_set<T, H, E, A>> {
    std::uint64_t operator()(const std::unordered_set<T, H, E, A>& s, std::uint64_t seed) const {
        std::uint64_t sum = 0, sum2 = 0;
        for (const auto& x : s) {
            std::uint64_t h = detail::splitmix64(detail::hash_element(x, seed) ^ seed);
            sum += h;
            sum2 += h * h;
        }
        return detail::splitmix64(seed ^ sum ^ detail::splitmix64(sum2) ^ detail::splitmix64(s.size()));
    }
};

template<class T, class H, class E, class A>
struct default_hash<std::unordered_multiset<T, H, E, A>> {
    std::uint64_t operator()(const std::unordered_multiset<T, H, E, A>& s, std::uint64_t seed) const {
        std::uint64_t sum = 0, sum2 = 0;
        for (const auto& x : s) {
            std::uint64_t h = detail::splitmix64(detail::hash_element(x, seed) ^ seed);
            sum += h;
            sum2 += h * h;
        }
        return detail::splitmix64(seed ^ sum ^ detail::splitmix64(sum2) ^ detail::splitmix64(s.size()));
    }
};

namespace detail {

template<class T>
std::uint64_t hash_element(const T& x, std::uint64_t seed) {
    if constexpr (std::is_integral_v<T>) return static_cast<std::uint64_t>(x);
    else if constexpr (std::is_enum_v<T>) {
        using U = std::underlying_type_t<T>;
        return static_cast<std::uint64_t>(static_cast<U>(x));
    } else return default_hash<T>{}(x, seed);
}

}

namespace detail {

// Eight control bytes are probed at once with plain 64-bit arithmetic (SWAR),
// so this works the same on x86 and ARM without SSE intrinsics.
struct ctrl_group {
    static constexpr std::size_t width = 8;
    static constexpr std::uint64_t lsbs = 0x0101010101010101ULL;
    static constexpr std::uint64_t msbs = 0x8080808080808080ULL;

    static std::uint64_t load(const std::uint8_t* p) {
        std::uint64_t x;
        std::memcpy(&x, p, sizeof(x));
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        x = __builtin_bswap64(x);
#endif
        return x;
    }

    // High bit set in every byte equal to h2. May report false positives, but
    // only on full slots, and every candidate is confirmed by comparing keys.
    static std::uint64_t match(std::uint64_t group, std::uint8_t h2) {
        const std::uint64_t x = group ^ (lsbs * h2);
        return (x - lsbs) & ~x & msbs;
    }

    static std::uint64_t match_empty(std::uint64_t group) {
        return group & (~group << 6) & msbs;
    }

    static std::uint64_t match_empty_or_deleted(std::uint64_t group) {
        return group & (~group << 7) & msbs;
    }

    static std::size_t lowest(std::uint64_t mask) {
        return static_cast<std::size_t>(__builtin_ctzll(mask)) >> 3;
    }
};

}

template<class K, class V, class Hash = default_hash<K>, class KeyEqual = std::equal_to<K>>
class hash_map {
    static_assert(std::is_nothrow_move_constructible_v<K>, "hash_map requires nothrow move constructible Key.");
    static_assert(std::is_nothrow_move_constructible_v<V>, "hash_map requires nothrow move constructible Value.");
    static_assert(std::is_nothrow_swappable_v<Hash>, "hash_map requires nothrow swappable Hash.");
    static_assert(std::is_nothrow_swappable_v<KeyEqual>, "hash_map requires nothrow swappable KeyEqual.");

    using value_type_impl = std::pair<K, V>;
    using group = detail::ctrl_group;
    using allocator = std::allocator<value_type_impl>;

    // Control byte per slot: EMPTY, DELETED, or the top 7 hash bits of a full slot.
    // The first group-1 bytes are mirrored after the end so any 8-byte window
    // starting inside the table can be loaded without wrapping.
    static constexpr std::uint8_t EMPTY = 0x80;
    static constexpr std::uint8_t DELETED = 0xFE;
    static constexpr std::size_t MIN_CAPACITY = 16;

    Hash hash_;
    KeyEqual equal_;
    std::uint64_t seed_ = detail::container_seed();
    std::uint8_t* ctrl_ = nullptr;
    value_type_impl* slots_ = nullptr;
    std::size_t capacity_ = 0;
    std::size_t size_ = 0;
    // Inserts into EMPTY slots still allowed before a rehash; tombstones count against it.
    std::size_t growth_left_ = 0;

    // Maximum load factor 7/8.
    static std::size_t threshold(std::size_t cap) { return cap - cap / 8; }

    static std::size_t normalize_capacity(std::size_t n) {
        std::size_t cap = MIN_CAPACITY;
        while (threshold(cap) < n) {
            if (cap > std::numeric_limits<std::size_t>::max() / 4) throw std::length_error("hash_map capacity overflow");
            cap <<= 1;
        }
        return cap;
    }

    static std::uint8_t h2_of(std::uint64_t h) { return static_cast<std::uint8_t>(h >> 57); }

    value_type_impl* value(std::size_t i) { return slots_ + i; }
    const value_type_impl* value(std::size_t i) const { return slots_ + i; }
    bool is_full(std::size_t i) const { return ctrl_[i] < EMPTY; }

    std::uint64_t get_hash(const K& key) const {
        if constexpr (std::is_same_v<Hash, default_hash<K>>) return hash_(key, seed_);
        else return detail::splitmix64(static_cast<std::uint64_t>(hash_(key)) ^ seed_);
    }

    static void set_ctrl(std::uint8_t* ctrl, std::size_t capacity, std::size_t i, std::uint8_t c) {
        ctrl[i] = c;
        if (i < group::width - 1) ctrl[capacity + i] = c;
    }

    // Quadratic probing over groups; visits every group when capacity is a power of two.
    static std::size_t find_free(const std::uint8_t* ctrl, std::size_t capacity, std::uint64_t h) {
        const std::size_t mask = capacity - 1;
        std::size_t pos = h & mask;
        for (std::size_t step = group::width;; step += group::width) {
            const std::uint64_t m = group::match_empty_or_deleted(group::load(ctrl + pos));
            if (m) return (pos + group::lowest(m)) & mask;
            pos = (pos + step) & mask;
        }
    }

    std::size_t find_index(const K& key, std::uint64_t h) const {
        if (!capacity_) return 0;
        const std::size_t mask = capacity_ - 1;
        const std::uint8_t h2 = h2_of(h);
        std::size_t pos = h & mask;
        for (std::size_t step = group::width;; step += group::width) {
            const std::uint64_t g = group::load(ctrl_ + pos);
            for (std::uint64_t m = group::match(g, h2); m; m &= m - 1) {
                const std::size_t i = (pos + group::lowest(m)) & mask;
                if (equal_(slots_[i].first, key)) return i;
            }
            if (group::match_empty(g)) return capacity_;
            pos = (pos + step) & mask;
        }
    }

    void release() noexcept {
        if (!capacity_) return;
        for (std::size_t i = 0; i < capacity_; ++i) if (is_full(i)) slots_[i].~value_type_impl();
        allocator().deallocate(slots_, capacity_);
        delete[] ctrl_;
        ctrl_ = nullptr;
        slots_ = nullptr;
    }

    void rehash(std::size_t new_capacity) {
        std::unique_ptr<std::uint8_t[]> ctrl(new std::uint8_t[new_capacity + group::width]);
        std::fill_n(ctrl.get(), new_capacity + group::width, EMPTY);
        value_type_impl* slots = allocator().allocate(new_capacity);
        for (std::size_t i = 0; i < capacity_; ++i) if (is_full(i)) {
            const std::uint64_t h = get_hash(slots_[i].first);
            const std::size_t p = find_free(ctrl.get(), new_capacity, h);
            new (slots + p) value_type_impl(std::move(slots_[i]));
            slots_[i].~value_type_impl();
            set_ctrl(ctrl.get(), new_capacity, p, h2_of(h));
        }
        if (capacity_) {
            allocator().deallocate(slots_, capacity_);
            delete[] ctrl_;
        }
        ctrl_ = ctrl.release();
        slots_ = slots;
        capacity_ = new_capacity;
        growth_left_ = threshold(capacity_) - size_;
    }

    void grow() {
        if (!capacity_) rehash(MIN_CAPACITY);
        // Mostly tombstones: clean up in place instead of doubling.
        else if (size_ * 2 < threshold(capacity_)) rehash(capacity_);
        else {
            if (capacity_ > std::numeric_limits<std::size_t>::max() / 4) throw std::length_error("hash_map capacity overflow");
            rehash(capacity_ * 2);
        }
    }

    template<class KeyArg, class... Args>
    std::pair<std::size_t, bool> emplace_impl(KeyArg&& key, Args&&... args) {
        const std::uint64_t h = get_hash(key);
        std::size_t p = find_index(key, h);
        if (p != capacity_) return {p, false};
        if (!capacity_) grow();
        p = find_free(ctrl_, capacity_, h);
        if (growth_left_ == 0 && ctrl_[p] == EMPTY) {
            grow();
            p = find_free(ctrl_, capacity_, h);
        }
        new (slots_ + p) value_type_impl(std::piecewise_construct, std::forward_as_tuple(std::forward<KeyArg>(key)), std::forward_as_tuple(std::forward<Args>(args)...));
        if (ctrl_[p] == EMPTY) --growth_left_;
        set_ctrl(ctrl_, capacity_, p, h2_of(h));
        ++size_;
        return {p, true};
    }

    void erase_at(std::size_t i) {
        slots_[i].~value_type_impl();
        --size_;
        // If every 8-slot window containing i also contains an EMPTY slot, no
        // probe ever passed over i, so it can become EMPTY instead of a tombstone.
        const std::size_t mask = capacity_ - 1;
        const std::uint64_t before = group::match_empty(group::load(ctrl_ + ((i - group::width) & mask)));
        const std::uint64_t after = group::match_empty(group::load(ctrl_ + i));
        const bool never_full = before && after &&
            (group::lowest(after) + (static_cast<std::size_t>(__builtin_clzll(before)) >> 3)) < group::width;
        if (never_full) {
            set_ctrl(ctrl_, capacity_, i, EMPTY);
            ++growth_left_;
        } else set_ctrl(ctrl_, capacity_, i, DELETED);
    }

public:
    using key_type = K;
    using mapped_type = V;
    using value_type = std::pair<K, V>;
    using size_type = std::size_t;

    template<bool IsConst>
    class basic_iterator {
        friend class hash_map;
        template<bool> friend class basic_iterator;
        using map_type = std::conditional_t<IsConst, const hash_map, hash_map>;
        map_type* map_ = nullptr;
        std::size_t index_ = 0;
        basic_iterator(map_type* map, std::size_t index) : map_(map), index_(index) { skip(); }
        // Scan 8 control bytes at a time; a full slot has its high bit clear.
        void skip() {
            if (!map_) return;
            const std::size_t capacity = map_->capacity_;
            while (index_ < capacity) {
                const std::uint64_t full = ~group::load(map_->ctrl_ + index_) & group::msbs;
                if (full) {
                    index_ += group::lowest(full);
                    if (index_ > capacity) index_ = capacity;  // matched a mirrored byte past the end
                    return;
                }
                index_ += group::width;
            }
            index_ = capacity;
        }
    public:
        using iterator_category = std::forward_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = std::pair<K, V>;
        using reference = std::conditional_t<IsConst, const value_type&, value_type&>;
        using pointer = std::conditional_t<IsConst, const value_type*, value_type*>;
        basic_iterator() = default;
        template<bool B = IsConst, std::enable_if_t<B, int> = 0>
        basic_iterator(const basic_iterator<false>& other) : map_(other.map_), index_(other.index_) {}
        reference operator*() const { return *map_->value(index_); }
        pointer operator->() const { return map_->value(index_); }
        basic_iterator& operator++() { ++index_; skip(); return *this; }
        basic_iterator operator++(decltype(0)) { auto t = *this; ++*this; return t; }
        template<bool B>
        bool operator==(const basic_iterator<B>& other) const { return map_ == other.map_ && index_ == other.index_; }
        template<bool B>
        bool operator!=(const basic_iterator<B>& other) const { return !(*this == other); }
    };

    using iterator = basic_iterator<false>;
    using const_iterator = basic_iterator<true>;

    // No allocation until the first insertion, so large arrays of maps are cheap.
    hash_map() : hash_(), equal_() {}
    explicit hash_map(const Hash& hash, const KeyEqual& equal = KeyEqual()) : hash_(hash), equal_(equal) {}

    hash_map(const hash_map& other) : hash_(other.hash_), equal_(other.equal_), seed_(other.seed_) {
        if (!other.size_) return;
        rehash(other.capacity_);
        try {
            for (const auto& x : other) try_emplace(x.first, x.second);
        } catch (...) {
            release();
            capacity_ = size_ = growth_left_ = 0;
            throw;
        }
    }

    hash_map(hash_map&& other) noexcept(std::is_nothrow_move_constructible_v<Hash> && std::is_nothrow_move_constructible_v<KeyEqual>)
        : hash_(std::move(other.hash_)), equal_(std::move(other.equal_)), seed_(other.seed_), ctrl_(other.ctrl_), slots_(other.slots_), capacity_(other.capacity_), size_(other.size_), growth_left_(other.growth_left_) {
        other.ctrl_ = nullptr;
        other.slots_ = nullptr;
        other.capacity_ = other.size_ = other.growth_left_ = 0;
    }

    hash_map& operator=(const hash_map& other) {
        if (this == &other) return *this;
        hash_map temp(other);
        swap(temp);
        return *this;
    }

    hash_map& operator=(hash_map&& other) noexcept(std::is_nothrow_move_constructible_v<Hash> && std::is_nothrow_move_constructible_v<KeyEqual> && std::is_nothrow_swappable_v<Hash> && std::is_nothrow_swappable_v<KeyEqual>) {
        if (this == &other) return *this;
        hash_map temp(std::move(other));
        swap(temp);
        return *this;
    }

    ~hash_map() { release(); }

    void swap(hash_map& other) noexcept(std::is_nothrow_swappable_v<Hash> && std::is_nothrow_swappable_v<KeyEqual>) {
        using std::swap;
        swap(hash_, other.hash_);
        swap(equal_, other.equal_);
        swap(seed_, other.seed_);
        swap(ctrl_, other.ctrl_);
        swap(slots_, other.slots_);
        swap(capacity_, other.capacity_);
        swap(size_, other.size_);
        swap(growth_left_, other.growth_left_);
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    iterator begin() { return iterator(this, 0); }
    iterator end() { return iterator(this, capacity_); }
    const_iterator begin() const { return const_iterator(this, 0); }
    const_iterator end() const { return const_iterator(this, capacity_); }
    const_iterator cbegin() const { return begin(); }
    const_iterator cend() const { return end(); }

    iterator find(const K& key) {
        return iterator(this, find_index(key, get_hash(key)));
    }
    const_iterator find(const K& key) const {
        return const_iterator(this, find_index(key, get_hash(key)));
    }
    bool contains(const K& key) const { return find_index(key, get_hash(key)) != capacity_; }
    std::size_t count(const K& key) const { return contains(key); }

    template<class... Args>
    std::pair<iterator, bool> try_emplace(const K& key, Args&&... args) {
        auto [i, inserted] = emplace_impl(key, std::forward<Args>(args)...);
        return {iterator(this, i), inserted};
    }
    template<class... Args>
    std::pair<iterator, bool> try_emplace(K&& key, Args&&... args) {
        auto [i, inserted] = emplace_impl(std::move(key), std::forward<Args>(args)...);
        return {iterator(this, i), inserted};
    }
    std::pair<iterator, bool> insert(const value_type& x) { return try_emplace(x.first, x.second); }
    std::pair<iterator, bool> insert(value_type&& x) { return try_emplace(std::move(x.first), std::move(x.second)); }

    // emplace_impl may reallocate slots_, so read it only after the call.
    V& operator[](const K& key) {
        const std::size_t i = emplace_impl(key).first;
        return slots_[i].second;
    }
    V& operator[](K&& key) {
        const std::size_t i = emplace_impl(std::move(key)).first;
        return slots_[i].second;
    }

    V& at(const K& key) {
        const std::size_t i = find_index(key, get_hash(key));
        if (i == capacity_) throw std::out_of_range("hash_map::at");
        return slots_[i].second;
    }
    const V& at(const K& key) const {
        const std::size_t i = find_index(key, get_hash(key));
        if (i == capacity_) throw std::out_of_range("hash_map::at");
        return slots_[i].second;
    }

    std::size_t erase(const K& key) {
        const std::size_t i = find_index(key, get_hash(key));
        if (i == capacity_) return 0;
        erase_at(i);
        return 1;
    }

    iterator erase(const_iterator pos) {
        const std::size_t i = pos.index_;
        if (pos.map_ != this || i >= capacity_ || !is_full(i)) return end();
        erase_at(i);
        return iterator(this, i + 1);
    }

    void clear() {
        if (!capacity_) return;
        for (std::size_t i = 0; i < capacity_; ++i) if (is_full(i)) slots_[i].~value_type_impl();
        std::fill_n(ctrl_, capacity_ + group::width, EMPTY);
        size_ = 0;
        growth_left_ = threshold(capacity_);
    }

    void reserve(std::size_t n) {
        const std::size_t need = normalize_capacity(n);
        if (need > capacity_) rehash(need);
    }

    bool verify() const {
        if (!capacity_) return size_ == 0 && !ctrl_ && !slots_;
        if ((capacity_ & (capacity_ - 1)) || capacity_ < MIN_CAPACITY) return false;
        std::size_t full = 0, deleted = 0, empty = 0;
        for (std::size_t i = 0; i < capacity_; ++i) {
            const std::uint8_t c = ctrl_[i];
            if (c < EMPTY) {
                ++full;
                const std::uint64_t h = get_hash(slots_[i].first);
                if (c != h2_of(h) || find_index(slots_[i].first, h) != i) return false;
            } else if (c == DELETED) ++deleted;
            else if (c == EMPTY) ++empty;
            else return false;
        }
        for (std::size_t i = 0; i + 1 < group::width; ++i) {
            if (ctrl_[capacity_ + i] != ctrl_[i]) return false;
        }
        return empty > 0 && full == size_ && size_ + deleted <= threshold(capacity_) &&
               growth_left_ == threshold(capacity_) - size_ - deleted;
    }
};

}

#endif
