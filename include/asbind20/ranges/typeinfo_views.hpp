#ifndef ASBIND20_RANGES_TYPEINFO_VIEWS_HPP
#define ASBIND20_RANGES_TYPEINFO_VIEWS_HPP

#pragma once

#include "common.hpp"
#include "../util/strutil.hpp"
#include "../detail/include_as.hpp"

namespace asbind20::ranges
{
namespace detail
{
    template <typename Derived>
    class typeinfo_based_view_interface : public view_interface<Derived>
    {
    public:
        using size_type = AS_NAMESPACE_QUALIFIER asUINT;

    protected:
        constexpr typeinfo_based_view_interface(
            const_typeinfo_pointer ti
        ) noexcept
            : m_ti(ti)
        {}

    public:
        [[nodiscard]]
        bool empty() const
        {
            return this->derived().size() == 0;
        }

        [[nodiscard]]
        constexpr const_typeinfo_pointer get_type_info() const noexcept
        {
            return m_ti;
        }

    private:
        constexpr Derived& derived() noexcept
        {
            return static_cast<Derived&>(*this);
        }

        constexpr const Derived& derived() const noexcept
        {
            return static_cast<const Derived&>(*this);
        }

    protected:
        const_typeinfo_pointer m_ti;
    };
} // namespace detail

class all_methods_view : public detail::typeinfo_based_view_interface<all_methods_view>
{
    using my_base = detail::typeinfo_based_view_interface<all_methods_view>;

public:
    class iterator : public detail::indexed_iterator_interface<iterator>
    {
        using my_base = detail::indexed_iterator_interface<iterator>;
        friend all_methods_view;
        friend my_base;

    public:
        using value_type = function_pointer;
        using size_type = typename my_base::size_type;

        constexpr iterator() noexcept = default;

    private:
        constexpr iterator(
            const all_methods_view* v,
            size_type idx
        ) noexcept
            : m_view(v), index(idx)
        {}

        const all_methods_view* m_view = nullptr;

        value_type get_value(size_type idx) const
        {
            ASBIND20_ASSERT(*this);
            return m_view->m_ti->GetMethodByIndex(idx, m_view->m_get_virtual);
        }

    public:
        size_type index = 0;
    };

    all_methods_view() = delete;
    constexpr all_methods_view(const all_methods_view&) noexcept = default;

    explicit constexpr all_methods_view(
        const_typeinfo_pointer ti,
        bool get_virtual = true
    ) noexcept
        : my_base(ti), m_get_virtual(get_virtual)
    {}

    explicit constexpr all_methods_view(
        const_typeinfo_reference ti,
        bool get_virtual = true
    ) noexcept
        : all_methods_view(std::addressof(ti), get_virtual)
    {}

    [[nodiscard]]
    size_type size() const
    {
        if(m_ti == nullptr) [[unlikely]]
            return 0;
        return m_ti->GetMethodCount();
    }

    [[nodiscard]]
    constexpr iterator begin() const noexcept
    {
        return {this, 0};
    }

    [[nodiscard]]
    iterator end() const noexcept
    {
        return {this, this->size()};
    }

private:
    bool m_get_virtual;
};

class all_behaviours_view :
    public detail::typeinfo_based_view_interface<all_behaviours_view>
{
    using my_base = detail::typeinfo_based_view_interface<all_behaviours_view>;

public:
    class iterator : public detail::indexed_iterator_interface<iterator>
    {
        using my_base = detail::indexed_iterator_interface<iterator>;
        friend all_behaviours_view;
        friend my_base;

    public:
        using value_type = std::pair<
            AS_NAMESPACE_QUALIFIER asEBehaviours,
            function_pointer>;
        using size_type = typename my_base::size_type;

        constexpr iterator() noexcept = default;

    private:
        constexpr iterator(
            const all_behaviours_view* v,
            size_type idx
        ) noexcept
            : m_view(v), index(idx)
        {}

        const all_behaviours_view* m_view = nullptr;

        value_type get_value(size_type idx) const
        {
            ASBIND20_ASSERT(*this);
            AS_NAMESPACE_QUALIFIER asEBehaviours beh;
            auto* f = m_view->m_ti->GetBehaviourByIndex(idx, &beh);
            return {beh, f};
        }

    public:
        size_type index = 0;
    };

    all_behaviours_view() = delete;
    constexpr all_behaviours_view(const all_behaviours_view&) noexcept = default;

    explicit constexpr all_behaviours_view(
        const_typeinfo_pointer ti
    ) noexcept
        : my_base(ti)
    {}

    explicit constexpr all_behaviours_view(
        const_typeinfo_reference ti
    ) noexcept
        : all_behaviours_view(std::addressof(ti))
    {}

    [[nodiscard]]
    size_type size() const
    {
        if(m_ti == nullptr) [[unlikely]]
            return 0;
        return m_ti->GetBehaviourCount();
    }

    [[nodiscard]]
    constexpr iterator begin() const noexcept
    {
        return {this, 0};
    }

    [[nodiscard]]
    iterator end() const noexcept
    {
        return {this, this->size()};
    }
};

class all_factories_view :
    public detail::typeinfo_based_view_interface<all_factories_view>
{
    using my_base = detail::typeinfo_based_view_interface<all_factories_view>;

public:
    class iterator : public detail::indexed_iterator_interface<iterator>
    {
        using my_base = detail::indexed_iterator_interface<iterator>;
        friend all_factories_view;
        friend my_base;

    public:
        using value_type = function_pointer;
        using size_type = typename my_base::size_type;

        constexpr iterator() noexcept = default;

    private:
        constexpr iterator(
            const all_factories_view* v,
            size_type idx
        ) noexcept
            : m_view(v), index(idx)
        {}

        const all_factories_view* m_view = nullptr;

        value_type get_value(size_type idx) const
        {
            ASBIND20_ASSERT(*this);
            return m_view->m_ti->GetFactoryByIndex(idx);
        }

    public:
        size_type index = 0;
    };

    all_factories_view() = delete;
    constexpr all_factories_view(const all_factories_view&) noexcept = default;

    explicit constexpr all_factories_view(
        const_typeinfo_pointer ti
    ) noexcept
        : my_base(ti)
    {}

    [[nodiscard]]
    size_type size() const
    {
        if(m_ti == nullptr) [[unlikely]]
            return 0;
        return m_ti->GetFactoryCount();
    }

    [[nodiscard]]
    constexpr iterator begin() const noexcept
    {
        return {this, 0};
    }

    [[nodiscard]]
    iterator end() const noexcept
    {
        return {this, this->size()};
    }
};

template <std::integral UnderlyingType = int>
class all_enum_values_view :
    public detail::typeinfo_based_view_interface<all_enum_values_view<UnderlyingType>>
{
    using my_base =
        detail::typeinfo_based_view_interface<all_enum_values_view<UnderlyingType>>;
    using size_type = typename my_base::size_type;

public:
#ifndef ASBIND20_HAS_SCRIPT_ENUM_UNDERLYING_TYPE
    static_assert(
        std::same_as<UnderlyingType, int>,
        "Older AngelScript (<= 2.38) only allows int as underlying type of enum"
    );

#endif

    using underlying_type = UnderlyingType;

    class iterator : public detail::indexed_iterator_interface<iterator>
    {
        using my_base = detail::indexed_iterator_interface<iterator>;
        friend all_enum_values_view;
        friend my_base;

    public:
        using size_type = AS_NAMESPACE_QUALIFIER asUINT;
        using value_type = std::pair<cstring_ref, UnderlyingType>;

        constexpr iterator() noexcept = default;

    private:
        constexpr iterator(const all_enum_values_view* view, size_type idx) noexcept
            : m_view(view), index(idx)
        {}

        const all_enum_values_view* m_view = nullptr;

        value_type get_value(size_type idx) const
        {
            ASBIND20_ASSERT(*this);
            compat::script_enum_value_type val;
            const char* name = m_view->m_ti->GetEnumValueByIndex(idx, &val);
            return {name, static_cast<UnderlyingType>(val)};
        }

    public:
        size_type index = 0;
    };

    all_enum_values_view() = delete;
    constexpr all_enum_values_view(const all_enum_values_view&) noexcept = default;

    explicit constexpr all_enum_values_view(
        const_typeinfo_pointer ti
    ) noexcept
        : my_base(ti)
    {}

    explicit constexpr all_enum_values_view(
        const_typeinfo_reference ti
    ) noexcept
        : all_enum_values_view(std::addressof(ti))
    {}

    [[nodiscard]]
    size_type size() const
    {
        if(this->m_ti == nullptr) [[unlikely]]
            return 0;
        return this->m_ti->GetEnumValueCount();
    }

    [[nodiscard]]
    constexpr iterator begin() const noexcept
    {
        return {this, 0};
    }

    [[nodiscard]]
    iterator end() const noexcept
    {
        return {this, this->size()};
    }
};

namespace views
{
    namespace detail
    {
        struct all_methods_t
        {
            constexpr all_methods_view operator()(
                typeinfo_pointer ti,
                bool get_virtual = true
            ) const
            {
                return all_methods_view(ti, get_virtual);
            }
        };
    } // namespace detail

    inline constexpr detail::all_methods_t all_methods{};

    namespace detail
    {
        struct all_behaviours_t
        {
            constexpr all_behaviours_view operator()(
                const_typeinfo_pointer ti
            ) const
            {
                return all_behaviours_view(ti);
            }
        };
    } // namespace detail

    inline constexpr detail::all_behaviours_t all_behaviours{};

    namespace detail
    {
        struct all_factories_t
        {
            constexpr all_factories_view operator()(
                const_typeinfo_pointer ti
            ) const
            {
                return all_factories_view(ti);
            }
        };
    } // namespace detail

    inline constexpr detail::all_factories_t all_factories{};

    namespace detail
    {
        template <typename UnderlyingType>
        struct all_enum_values_of_t
        {
            constexpr all_enum_values_view<UnderlyingType> operator()(
                const_typeinfo_pointer ti
            ) const
            {
                return all_enum_values_view<UnderlyingType>(ti);
            }
        };
    } // namespace detail

    inline constexpr detail::all_enum_values_of_t<int> all_enum_values{};
    template <std::integral Underlying>
    inline constexpr detail::all_enum_values_of_t<Underlying> all_enum_values_of{};
} // namespace views
} // namespace asbind20::ranges

#endif
