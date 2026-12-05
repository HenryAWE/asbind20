#ifndef ASBIND20_IO_SCRIPT_ENUM_IO_HPP
#define ASBIND20_IO_SCRIPT_ENUM_IO_HPP

#include <iterator>
#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include "../fwd.hpp"

namespace asbind20::io
{
class enum_names_map
{
public:
    using key_type = compat::script_enum_value_type;
    using mapped_type = std::string;
    using container_type = std::multimap<key_type, mapped_type>;
    using value_type = container_type::value_type;
    using const_iterator = container_type::const_iterator;
    using iterator = const_iterator;
    using size_type = std::size_t;

    enum_names_map() = delete;
    enum_names_map(const enum_names_map&) = default;
    enum_names_map(enum_names_map&&) noexcept = default;

    enum_names_map& operator=(const enum_names_map&) = default;
    enum_names_map& operator=(enum_names_map&&) noexcept = default;

    explicit enum_names_map(const_typeinfo_pointer ti)
    {
        if(!ti) [[unlikely]]
            return;
        construct_from(*ti);
    }

    explicit enum_names_map(const_typeinfo_reference ti)
        : enum_names_map(std::addressof(ti)) {}

    [[nodiscard]]
    size_type size() const noexcept
    {
        return m_strs.size();
    }

    [[nodiscard]]
    size_type unique_key_count() const noexcept
    {
        size_type result = 0;
        for(auto it = m_strs.begin(); it != m_strs.end();)
        {
            ++result;
            it = m_strs.upper_bound(it->first);
        }
        return result;
    }

    /**
     * @brief Find the first name registered for the given value
     *
     * @note `std::multimap::find` may return @b any element with an equivalent key, so use
     *       `lower_bound` to always get the first declared name.
     */
    [[nodiscard]]
    const_iterator find_first(key_type key) const noexcept
    {
        const auto it = m_strs.lower_bound(key);
        if(it != m_strs.end() && it->first != key)
            return m_strs.end();
        return it;
    }

    [[nodiscard]]
    bool empty() const noexcept
    {
        return size() == 0;
    }

    explicit operator bool() const noexcept
    {
        return !empty();
    }

    [[nodiscard]]
    size_type count(key_type key) const noexcept
    {
        return m_strs.count(key);
    }

    [[nodiscard]]
    bool is_ambiguous(key_type key) const noexcept
    {
        return count(key) > 1;
    }

    [[nodiscard]]
    bool contains(key_type key) const noexcept
    {
        return m_strs.contains(key);
    }

    template <typename OutputIt>
    OutputIt copy_description_to(OutputIt out, key_type key) const
    {
        const auto it = find_first(key);
        if(it != m_strs.end())
        {
            const auto& str = it->second;
            return std::copy(str.cbegin(), str.cend(), out);
        }

        const bool has_name = !m_type_name.empty();
        if(has_name)
        {
            out = std::copy(m_type_name.cbegin(), m_type_name.cend(), out);
            *out = '(';
            ++out;
        }

        {
            using std::to_string;
            const std::string val = to_string(key);
            out = std::copy(val.cbegin(), val.cend(), out);
        }

        if(has_name)
        {
            *out = ')';
            ++out;
        }

        return out;
    }

    [[nodiscard]]
    std::string description(key_type key) const
    {
        std::string result;
        copy_description_to(std::back_inserter(result), key);
        return result;
    }

    const_iterator cbegin() const noexcept
    {
        return m_strs.cbegin();
    }

    const_iterator cend() const noexcept
    {
        return m_strs.cend();
    }

    iterator begin() const noexcept
    {
        return cbegin();
    }

    iterator end() const noexcept
    {
        return cend();
    }

    const std::string& get_type_name() const noexcept
    {
        return m_type_name;
    }

    const container_type& get_container() const noexcept
    {
        return m_strs;
    }

private:
    std::string m_type_name;
    container_type m_strs;

    void construct_from(const_typeinfo_reference ti)
    {
        auto count = ti.GetEnumValueCount();
        // Insertion order matters: `insert` without hint appends to the
        // equivalent-key range, so `lower_bound` yields the first declared name.
        for(decltype(count) i = 0; i < count; ++i)
        {
            key_type key;
            const char* name = ti.GetEnumValueByIndex(i, &key);
            m_strs.insert(std::make_pair(key, name));
        }

        if(count == 0) [[unlikely]]
            return; // not a enum
        // Only save type name for enum
        m_type_name = ti.GetName();
    }
};
} // namespace asbind20::io

#endif
