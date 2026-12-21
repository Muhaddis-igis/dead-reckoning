#pragma once
// Generic append-only, chronologically ordered container (class template).
// EventLogger stores events in it; nothing can be removed or reordered,
// which is what keeps the recorded history trustworthy for replay.

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace dr {

// [CS-212: Templates and container classes] class template: append-only container
template <typename T>
class OrderedLog {
public:
    using const_iterator = typename std::vector<T>::const_iterator;

    void append(T item) { m_items.push_back(std::move(item)); }

    const T& at(std::size_t index) const
    {
        if (index >= m_items.size())
            throw std::out_of_range("OrderedLog index out of range");
        return m_items[index];
    }
    // [CS-212: Operator overloading] subscript on the template container
    const T& operator[](std::size_t index) const { return at(index); }
    const T& back() const { return at(m_items.size() - 1); }

    std::size_t size() const { return m_items.size(); }
    bool empty() const { return m_items.empty(); }
    void clear() { m_items.clear(); }

    const_iterator begin() const { return m_items.begin(); }
    const_iterator end() const { return m_items.end(); }

    // Calls fn for the first `count` items in order (used by replay).
    template <typename Fn>
    void forEachUpTo(std::size_t count, Fn fn) const
    {
        const std::size_t n = count < m_items.size() ? count : m_items.size();
        for (std::size_t i = 0; i < n; ++i)
            fn(m_items[i]);
    }

private:
    std::vector<T> m_items;
};

} // namespace dr
