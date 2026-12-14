#ifndef ZZ_LIBRARY_MONOTONIC_STACK_HPP
#define ZZ_LIBRARY_MONOTONIC_STACK_HPP

namespace zzlib {

template<class T>
class monotonic_stack {
private:
    std::size_t size_ = 0;
    std::vector<int> next_less_;
    std::vector<int> next_leq_;
    std::vector<int> next_greater_;
    std::vector<int> next_geq_;
    std::vector<int> prev_less_;
    std::vector<int> prev_leq_;
    std::vector<int> prev_greater_;
    std::vector<int> prev_geq_;

    // One left-to-right pass fills a pair of answers: an index popped by i has
    // i as its "next" answer, and whatever survives on the stack is i's "prev".
    // pop(top, cur) says when values[top] is popped by values[cur].
    template<class Pop>
    static void build_pair(const std::vector<T>& values, Pop pop, std::vector<int>& next, std::vector<int>& prev) {
        const int n = static_cast<int>(values.size());
        next.assign(static_cast<std::size_t>(n), -1);
        prev.assign(static_cast<std::size_t>(n), -1);
        std::vector<int> stack;
        stack.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            const T& current = values[static_cast<std::size_t>(i)];
            while (!stack.empty() && pop(values[static_cast<std::size_t>(stack.back())], current)) {
                next[static_cast<std::size_t>(stack.back())] = i;
                stack.pop_back();
            }
            if (!stack.empty()) prev[static_cast<std::size_t>(i)] = stack.back();
            stack.push_back(i);
        }
    }

public:
    class reference {
        friend class monotonic_stack;

        const monotonic_stack* owner_;
        int index_;

        reference(const monotonic_stack* owner, int index) : owner_(owner), index_(index) {}

    public:
        int next_less() const { return owner_->next_less_[static_cast<std::size_t>(index_)]; }
        int next_leq() const { return owner_->next_leq_[static_cast<std::size_t>(index_)]; }
        int next_greater() const { return owner_->next_greater_[static_cast<std::size_t>(index_)]; }
        int next_geq() const { return owner_->next_geq_[static_cast<std::size_t>(index_)]; }
        int prev_less() const { return owner_->prev_less_[static_cast<std::size_t>(index_)]; }
        int prev_leq() const { return owner_->prev_leq_[static_cast<std::size_t>(index_)]; }
        int prev_greater() const { return owner_->prev_greater_[static_cast<std::size_t>(index_)]; }
        int prev_geq() const { return owner_->prev_geq_[static_cast<std::size_t>(index_)]; }
    };

    monotonic_stack() = default;

    explicit monotonic_stack(const std::vector<T>& values) {
        init(values);
    }

    void init(const std::vector<T>& values) {
        size_ = values.size();
        build_pair(values, [](const T& top, const T& cur) { return cur < top; }, next_less_, prev_leq_);
        build_pair(values, [](const T& top, const T& cur) { return !(top < cur); }, next_leq_, prev_less_);
        build_pair(values, [](const T& top, const T& cur) { return top < cur; }, next_greater_, prev_geq_);
        build_pair(values, [](const T& top, const T& cur) { return !(cur < top); }, next_geq_, prev_greater_);
    }

    reference operator[](int index) const {
        return reference(this, index);
    }

    reference at(int index) const {
        if (index < 0 || static_cast<std::size_t>(index) >= size_) {
            throw std::out_of_range("zzlib::monotonic_stack: index out of range");
        }
        return reference(this, index);
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
};

} // namespace zzlib

#endif // ZZ_LIBRARY_MONOTONIC_STACK_HPP
