#ifndef ASBIND20_IO_SCRIPT_ENUM_IO_HPP
#define ASBIND20_IO_SCRIPT_ENUM_IO_HPP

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
    using underlying_type = std::multimap<key_type, mapped_type>;
    using value_type = underlying_type::value_type;
    using const_iterator = underlying_type::const_iterator;
    using iterator = const_iterator;
    using size_type = std::size_t;

    explicit enum_names_map(typeinfo_pointer ti)
    {
        if(!ti) [[unlikely]]
            return;
        m_type_name = ti->GetName();
        construct_from(*ti);
    }

    explicit enum_names_map(typeinfo_reference ti)
        : enum_names_map(std::addressof(ti)) {}

    [[nodiscard]]
    size_type size() const noexcept
    {
        return m_strs.size();
    }

    [[nodiscard]]
    size_type unique_key_count() const
    {
        if(m_strs.empty())
            return 0;

        size_type result = 1;
        auto prev = m_strs.begin();

        for(auto it = std::next(prev); it != m_strs.end(); ++it)
        {
            if(prev->first == it->first)
            {
                ++result;
                prev = it;
            }
        }
        return result;
    }

    [[nodiscard]]
    bool empty() const noexcept
    {
        return size() == 0;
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
        const auto it = find_first(key);
        if(it != m_strs.end())
            return it->second;

        using std::to_string;
        if(m_type_name.empty())
            return to_string(key);

        return m_type_name + '(' + to_string(key) + ')';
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

private:
    std::string m_type_name;
    underlying_type m_strs;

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
    }
};
} // namespace asbind20::io

#endif
