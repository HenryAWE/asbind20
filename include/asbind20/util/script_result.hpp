/**
 * @file script_result.hpp
 * @author HenryAWE
 * @brief Script result holder like std::expected
 */

#ifndef ASBIND20_UTIL_SCRIPT_RESULT_HPP
#define ASBIND20_UTIL_SCRIPT_RESULT_HPP

#include <cstddef>
#include <compare>
#include <concepts>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include "../fwd.hpp"
#include "../detail/err_handler.hpp"
#include "../detail/cmp_helpers.hpp"
#include "../io/to_string.hpp"
#ifdef ASBIND20_HAS_LIB_EXPECTED
#    include <expected>
#endif

namespace asbind20
{
class bad_script_result_access : public std::exception
{
public:
    [[nodiscard]]
    const char* what() const noexcept override
    {
        return "bad script result access";
    }
};

struct bad_script_result_t
{};

inline constexpr bad_script_result_t bad_script_result{};

enum class script_result_policy
{
    nonnegative,
    return_code,
    context_state
};

namespace detail
{
    template <script_result_policy Policy>
    struct script_result_policy_helper;

    template <>
    struct script_result_policy_helper<script_result_policy::nonnegative>
    {
        using error_type = int;

        static constexpr bool has_value(error_type e) noexcept
        {
            return e >= 0;
        }

        static std::string error_description(error_type e)
        {
            using std::to_string;
            return to_string(e);
        }

        static constexpr error_type bad_status =
            AS_NAMESPACE_QUALIFIER asERROR; // -1
        static constexpr error_type good_status =
            AS_NAMESPACE_QUALIFIER asSUCCESS; // 0
    };

    template <>
    struct script_result_policy_helper<script_result_policy::return_code>
    {
        using error_type = AS_NAMESPACE_QUALIFIER asERetCodes;

        static constexpr bool has_value(error_type e) noexcept
        {
            return static_cast<int>(e) >= 0;
        }

        static std::string error_description(error_type e)
        {
            // From IO module
            return to_string(e);
        }

        static constexpr error_type bad_status =
            AS_NAMESPACE_QUALIFIER asERROR;
        static constexpr error_type good_status =
            AS_NAMESPACE_QUALIFIER asSUCCESS;
    };

    template <>
    struct script_result_policy_helper<script_result_policy::context_state>
    {
        using error_type = AS_NAMESPACE_QUALIFIER asEContextState;

        static constexpr bool has_value(error_type e) noexcept
        {
            return e == AS_NAMESPACE_QUALIFIER asEXECUTION_FINISHED;
        }

        static std::string error_description(error_type e)
        {
            // From IO module
            return to_string(e);
        }

        static constexpr error_type bad_status =
            AS_NAMESPACE_QUALIFIER asEXECUTION_ERROR;
        static constexpr error_type good_status =
            AS_NAMESPACE_QUALIFIER asEXECUTION_FINISHED;
    };
} // namespace detail

template <script_result_policy Policy = script_result_policy::nonnegative>
class script_result_base
{
    using helper = detail::script_result_policy_helper<Policy>;

public:
    using error_type = typename helper::error_type;

    class bad_access : public bad_script_result_access
    {
    public:
        using error_type = typename helper::error_type;

        bad_access() = delete;
        constexpr bad_access(const bad_access&) noexcept = default;

        explicit constexpr bad_access(error_type status) noexcept
            : m_status(status) {}

        [[nodiscard]]
        constexpr error_type get_error() const noexcept
        {
            return m_status;
        }

        [[nodiscard]]
        std::string error_description() const
        {
            return helper::error_description(get_error());
        }

    private:
        error_type m_status;
    };

    static constexpr script_result_policy get_result_policy() noexcept
    {
        return Policy;
    }

protected:
    [[noreturn]]
    static void throw_bad_access(error_type status)
    {
        detail::throw_<bad_access>(status);
    }
};

template <
    typename T,
    script_result_policy Policy = script_result_policy::nonnegative>
class script_result : public script_result_base<Policy>
{
    using my_base = script_result_base<Policy>;
    using helper = detail::script_result_policy_helper<Policy>;

    static_assert(
        !std::same_as<std::remove_cv_t<T>, bad_script_result_t>,
        "invalid script result type"
    );

public:
    using value_type = T;
    using error_type = typename helper::error_type;

    using reference_type = value_type&;
    using const_reference_type = const value_type&;

    template <typename U>
    using rebind = script_result<U, Policy>;

    constexpr script_result(bad_script_result_t, error_type e) noexcept
    {
        // The error status shouldn't have value for this constructor
        if(helper::has_value(e)) [[unlikely]]
            e = helper::bad_status;
        m_status = e;
    }

    explicit constexpr script_result(const T& value, error_type status = helper::good_status)
        : script_result(
              std::piecewise_construct,
              std::forward_as_tuple(value),
              std::forward_as_tuple(status)
          )
    {}

    explicit constexpr script_result(
        T&& value, error_type status = helper::good_status
    ) noexcept(std::is_nothrow_move_constructible_v<T>)
        : script_result(
              std::piecewise_construct,
              std::forward_as_tuple(std::move(value)),
              std::forward_as_tuple(status)
          )
    {}

    template <typename... Args1, typename Args2>
    constexpr script_result(
        std::piecewise_construct_t,
        std::tuple<Args1...> args,
        std::tuple<Args2> status
    ) noexcept(std::is_nothrow_constructible_v<T, Args1...> && std::is_nothrow_constructible_v<error_type, Args2>)
    {
        [&]<std::size_t... Is>(std::index_sequence<Is...>)
        {
            this->val_emplace_impl(
                std::forward<Args1>(std::get<Is>(args))...
            );
        }(std::make_index_sequence<sizeof...(Args1)>{});

        auto e = static_cast<error_type>(std::get<0>(status));
        if(!helper::has_value(e)) [[unlikely]]
            e = helper::good_status;
        m_status = e;
    }

    constexpr script_result(script_result&& other) noexcept(
        std::is_nothrow_move_constructible_v<value_type>
    )
        : m_status(other.m_status)
    {
        if(has_value())
            val_emplace_impl(std::move(other.m_value));
    }

    constexpr script_result(const script_result& other)
        : m_status(other.m_status)
    {
        if(has_value())
            val_emplace_impl(other.m_value);
    }

    constexpr script_result& operator=(const script_result& other)
    {
        if(this == &other)
            return *this;

        if(other.has_value())
        {
            if(has_value())
                m_value = other.m_value;
            else
            {
                m_status = helper::bad_status;
                val_emplace_impl(other.m_value);
            }
        }
        else if(has_value())
            destroy_impl();

        m_status = other.m_status;
        return *this;
    }

    constexpr script_result& operator=(script_result&& other) noexcept(
        std::is_nothrow_move_constructible_v<value_type> &&
        std::is_nothrow_move_assignable_v<value_type>
    )
    {
        if(this == &other)
            return *this;

        if(other.has_value())
        {
            if(has_value())
                m_value = std::move(other.m_value);
            else
            {
                m_status = helper::bad_status;
                val_emplace_impl(std::move(other.m_value));
            }
        }
        else if(has_value())
            destroy_impl();

        m_status = other.m_status;
        return *this;
    }

    constexpr ~script_result()
    {
        if(has_value())
            destroy_impl();
    }

    [[nodiscard]]
    constexpr bool has_value() const noexcept
    {
        return helper::has_value(m_status);
    }

    explicit constexpr operator bool() const noexcept
    {
        return has_value();
    }

    template <typename... Args>
    constexpr void emplace_value(Args&&... args)
    {
        if(has_value())
            destroy_impl();
        m_status = helper::bad_status;
        this->val_emplace_impl(std::forward<Args>(args)...);
        m_status = helper::good_status;
    }

    constexpr value_type& operator*() & noexcept
    {
        return m_value;
    }

    constexpr value_type&& operator*() && noexcept
    {
        return std::move(m_value);
    }

    constexpr const value_type& operator*() const& noexcept
    {
        return m_value;
    }

    constexpr const value_type&& operator*() const&& noexcept
    {
        return std::move(m_value);
    }

    constexpr value_type* operator->() noexcept
    {
        return std::addressof(m_value);
    }

    constexpr const value_type* operator->() const noexcept
    {
        return std::addressof(m_value);
    }

    constexpr value_type& value() &
    {
        if(!has_value()) [[unlikely]]
            my_base::throw_bad_access(m_status);
        return m_value;
    }

    constexpr value_type&& value() &&
    {
        if(!has_value()) [[unlikely]]
            my_base::throw_bad_access(m_status);
        return std::move(m_value);
    }

    constexpr const value_type& value() const&
    {
        if(!has_value()) [[unlikely]]
            my_base::throw_bad_access(m_status);
        return m_value;
    }

    constexpr const value_type&& value() const&&
    {
        if(!has_value()) [[unlikely]]
            my_base::throw_bad_access(m_status);
        return std::move(m_value);
    }

    [[nodiscard]]
    constexpr error_type error() const noexcept
    {
        return m_status;
    }

    [[nodiscard]]
    std::string error_description() const
    {
        return helper::error_description(m_status);
    }

    template <std::convertible_to<value_type> U>
    constexpr value_type value_or(U&& alt)
    {
        return *this ? m_value : std::forward<U>(alt);
    }

#define ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL(arg_type, arg_src)             \
    using val_t = std::remove_cvref_t<std::invoke_result_t<F, arg_type>>;    \
    if(!has_value())                                                         \
        return script_result<val_t, Policy>(bad_script_result, m_status);    \
    if constexpr(std::is_void_v<val_t>)                                      \
    {                                                                        \
        std::invoke(std::forward<F>(f), arg_src);                            \
        return script_result<void, Policy>(                                  \
            std::piecewise_construct,                                        \
            std::tuple<>{},                                                  \
            std::forward_as_tuple(m_status)                                  \
        );                                                                   \
    }                                                                        \
    else                                                                     \
    {                                                                        \
        return script_result<val_t, Policy>(                                 \
            std::piecewise_construct,                                        \
            std::forward_as_tuple(std::invoke(std::forward<F>(f), arg_src)), \
            std::forward_as_tuple(m_status)                                  \
        );                                                                   \
    }

    template <typename F>
    constexpr auto transform(F&& f) &
    {
        ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL(value_type&, m_value);
    }

    template <typename F>
    constexpr auto transform(F&& f) &&
    {
        ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL(value_type&&, std::move(m_value));
    }

    template <typename F>
    constexpr auto transform(F&& f) const&
    {
        ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL(const value_type&, m_value);
    }

    template <typename F>
    constexpr auto transform(F&& f) const&&
    {
        ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL(const value_type&&, std::move(m_value));
    }

#undef ASBIND20_SCRIPT_RESULT_TRANSFORM_IMPL

    template <typename F>
    constexpr auto and_then(F&& f) &
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F, value_type&>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f), m_value);
    }

    template <typename F>
    constexpr auto and_then(F&& f) &&
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F, value_type&&>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f), std::move(m_value));
    }

    template <typename F>
    constexpr auto and_then(F&& f) const&
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F, const value_type&>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f), m_value);
    }

    template <typename F>
    constexpr auto and_then(F&& f) const&&
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F, const value_type&&>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f), std::move(m_value));
    }

    template <typename F>
    constexpr auto or_else(F&& f) &
    {
        if(has_value())
            return *this;
        return std::invoke(std::forward<F>(f), m_status);
    }

    template <typename F>
    constexpr auto or_else(F&& f) &&
    {
        if(has_value())
            return std::move(*this);
        return std::invoke(std::forward<F>(f), std::move(m_status));
    }

    template <typename F>
    constexpr auto or_else(F&& f) const&
    {
        if(has_value())
            return *this;
        return std::invoke(std::forward<F>(f), m_status);
    }

    template <typename F>
    constexpr auto or_else(F&& f) const&&
    {
        if(has_value())
            return std::move(*this);
        return std::invoke(std::forward<F>(f), std::move(m_status));
    }

    constexpr void swap(script_result& other) noexcept(
        std::is_nothrow_move_constructible_v<value_type> &&
        std::is_nothrow_move_assignable_v<value_type>
    )
    {
        if(this == &other)
            return;

        using std::swap;

        if(has_value())
        {
            if(other.has_value())
            {
                swap(m_value, other.m_value);
                swap(m_status, other.m_status);
            }
            else
            {
                other.val_emplace_impl(std::move(m_value));
                destroy_impl();

                swap(m_status, other.m_status);
            }
        }
        else if(other.has_value())
        {
            val_emplace_impl(std::move(other.m_value));
            other.destroy_impl();

            swap(m_status, other.m_status);
        }
        else
            swap(m_status, other.m_status);
    }

    using optional_type = std::optional<value_type>;

    [[nodiscard]]
    constexpr optional_type to_optional() &
    {
        if(!has_value())
            return std::nullopt;
        return optional_type(m_value);
    }

    [[nodiscard]]
    constexpr optional_type to_optional() &&
    {
        if(!has_value())
            return std::nullopt;
        return optional_type(std::move(m_value));
    }

    [[nodiscard]]
    constexpr optional_type to_optional() const&
    {
        if(!has_value())
            return std::nullopt;
        return optional_type(m_value);
    }

    [[nodiscard]]
    constexpr optional_type to_optional() const&&
    {
        if(!has_value())
            return std::nullopt;
        return optional_type(std::move(m_value));
    }


#ifdef ASBIND20_HAS_LIB_EXPECTED

    using expected_type = std::expected<T, error_type>;

    [[nodiscard]]
    constexpr expected_type to_expected() &
    {
        if(has_value())
            return expected_type(m_value);
        return std::unexpected<error_type>(error());
    }

    [[nodiscard]]
    constexpr expected_type to_expected() &&
    {
        if(has_value())
            return expected_type(std::move(m_value));
        return std::unexpected<error_type>(error());
    }

    [[nodiscard]]
    constexpr expected_type to_expected() const&
    {
        if(has_value())
            return expected_type(m_value);
        return std::unexpected<error_type>(error());
    }

    [[nodiscard]]
    constexpr expected_type to_expected() const&&
    {
        if(has_value())
            return expected_type(std::move(m_value));
        return std::unexpected<error_type>(error());
    }

#endif

private:
    union
    {
        value_type m_value;
    };

    error_type m_status = helper::bad_status;

    constexpr void destroy_impl()
    {
        std::destroy_at(std::addressof(m_value));
    }

    template <typename... Args>
    constexpr void val_emplace_impl(Args&&... args)
    {
        std::construct_at(std::addressof(m_value), std::forward<Args>(args)...);
    }
};

template <typename T, script_result_policy Policy>
class script_result<T&, Policy> : public script_result_base<Policy>
{
    using my_base = script_result_base<Policy>;
    using helper = detail::script_result_policy_helper<Policy>;

public:
    using value_type = T&;
    using error_type = typename helper::error_type;

    template <typename U>
    using rebind = script_result<U, Policy>;

    constexpr script_result(bad_script_result_t, error_type e) noexcept
    {
        if(helper::has_value(e)) [[unlikely]]
            e = helper::bad_status;
        m_status = e;
    }

    explicit constexpr script_result(T& val, error_type e = helper::good_status) noexcept
        : m_ptr(std::addressof(val))
    {
        if(!helper::has_value(e)) [[unlikely]]
            e = helper::good_status;
        m_status = e;
    }

    constexpr script_result(const script_result& other) noexcept = default;

    script_result& operator=(const script_result& other) noexcept = default;

    template <typename Arg>
    constexpr script_result(
        std::piecewise_construct_t,
        std::tuple<Arg> arg,
        std::tuple<error_type> status
    )
        : m_ptr(std::addressof(static_cast<T&>(std::get<0>(arg)))),
          m_status(std::get<0>(status))
    {}

    [[nodiscard]]
    constexpr bool has_value() const noexcept
    {
        return helper::has_value(m_status);
    }

    explicit constexpr operator bool() const noexcept
    {
        return has_value();
    }

    constexpr T& operator*() const noexcept
    {
        ASBIND20_ASSERT(*this);
        return *m_ptr;
    }

    [[nodiscard]]
    constexpr error_type error() const noexcept
    {
        return m_status;
    }

    [[nodiscard]]
    std::string error_description() const
    {
        return helper::error_description(m_status);
    }

    constexpr T& value() const
    {
        if(!has_value())
            my_base::throw_bad_access(m_status);
        return *m_ptr;
    }

    template <typename U>
    constexpr T value_or(U&& alt) const
    {
        return has_value() ? *m_ptr : std::forward<U>(alt);
    }

    template <typename F>
    constexpr auto transform(F&& f) const
    {
        using val_t = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
        if(!has_value())
            return script_result<val_t, Policy>(bad_script_result, m_status);

        if constexpr(std::is_void_v<val_t>)
        {
            std::invoke(std::forward<F>(f), *m_ptr);
            return script_result<void, Policy>(
                std::piecewise_construct,
                std::tuple<>{},
                std::forward_as_tuple(m_status)
            );
        }
        else
        {
            return script_result<val_t, Policy>(
                std::piecewise_construct,
                std::forward_as_tuple(std::invoke(std::forward<F>(f), *m_ptr)),
                std::forward_as_tuple(m_status)
            );
        }
    }

    template <typename F>
    constexpr auto and_then(F&& f) const
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f), *m_ptr);
    }

    template <typename F>
    constexpr auto or_else(F&& f) const
    {
        if(has_value())
            return *this;
        return std::invoke(std::forward<F>(f), error());
    }

    constexpr void swap(script_result& other) noexcept
    {
        if(this == &other)
            return;

        using std::swap;

        swap(m_ptr, other.m_ptr);
        swap(m_status, other.m_status);
    }

private:
    T* m_ptr;
    error_type m_status = helper::bad_status;
};

/**
 * @brief Script result for void type
 */
template <script_result_policy Policy>
class script_result<void, Policy> : public script_result_base<Policy>
{
    using my_base = script_result_base<Policy>;
    using helper = detail::script_result_policy_helper<Policy>;

public:
    using value_type = void;
    using error_type = typename helper::error_type;

    template <typename U>
    using rebind = script_result<U, Policy>;

    constexpr script_result() noexcept
        : m_status(helper::good_status)
    {}

    constexpr script_result(const script_result&) noexcept = default;

    script_result& operator=(const script_result&) noexcept = default;
    script_result& operator=(script_result&&) noexcept = default;

    constexpr script_result(bad_script_result_t, error_type e) noexcept
    {
        // The error status shouldn't have value for this constructor
        if(helper::has_value(e)) [[unlikely]]
            e = helper::bad_status;
        m_status = e;
    }

    // For consistency with the general version
    constexpr script_result(
        std::piecewise_construct_t,
        std::tuple<> args,
        std::tuple<error_type> status
    )
        : m_status(std::get<0>(status))
    {
        (void)args;
    }

    // For consistency with the general version
    explicit constexpr script_result(error_type status) noexcept
        : m_status(status)
    {}

    [[nodiscard]]
    constexpr bool has_value() const noexcept
    {
        return helper::has_value(m_status);
    }

    explicit constexpr operator bool() const noexcept
    {
        return has_value();
    }

    constexpr void emplace_value() noexcept
    {
        m_status = helper::good_status;
    }

    constexpr void operator*() const noexcept
    {
        ASBIND20_ASSERT(has_value());
    }

    constexpr void value() const
    {
        if(!has_value()) [[unlikely]]
            my_base::throw_bad_access(m_status);
    }

    [[nodiscard]]
    constexpr error_type error() const noexcept
    {
        return m_status;
    }

    [[nodiscard]]
    std::string error_description() const
    {
        return helper::error_description(m_status);
    }

    template <typename F>
    constexpr auto transform(F&& f) const
    {
        using val_t = std::remove_cvref_t<std::invoke_result_t<F>>;
        if(!has_value())
            return script_result<val_t, Policy>(bad_script_result, m_status);

        if constexpr(std::is_void_v<val_t>)
        {
            std::invoke(std::forward<F>(f));
            return script_result<void, Policy>(
                std::piecewise_construct,
                std::tuple<>{},
                std::forward_as_tuple(m_status)
            );
        }
        else
        {
            return script_result<val_t, Policy>(
                std::piecewise_construct,
                std::forward_as_tuple(std::invoke(std::forward<F>(f))),
                std::forward_as_tuple(m_status)
            );
        }
    }

    template <typename F>
    constexpr auto and_then(F&& f) const
    {
        using ret_t = std::remove_cvref_t<std::invoke_result_t<F>>;
        if(!has_value())
            return ret_t{bad_script_result, m_status};
        return std::invoke(std::forward<F>(f));
    }

    template <typename F>
    constexpr auto or_else(F&& f) const
    {
        if(has_value())
            return *this;
        return std::invoke(std::forward<F>(f), error());
    }

    constexpr void swap(script_result& other) noexcept
    {
        if(this == &other)
            return;

        using std::swap;

        swap(m_status, other.m_status);
    }

    error_type m_status = helper::bad_status;
};

template <typename T, script_result_policy Policy>
constexpr void swap(
    script_result<T, Policy>& lhs,
    script_result<T, Policy>& rhs
) noexcept(noexcept(lhs.swap(rhs)))
{
    lhs.swap(rhs);
}

namespace detail
{
    template <typename T>
    struct is_script_result_helper : std::false_type
    {};

    template <typename T, script_result_policy Policy>
    struct is_script_result_helper<script_result<T, Policy>> : std::true_type
    {};
} // namespace detail

template <typename T>
struct is_script_result : detail::is_script_result_helper<T>
{};

template <typename T>
inline constexpr bool is_script_result_v = is_script_result<T>::value;

template <typename T1, typename T2, script_result_policy Policy>
requires(detail::check_op_eq<T1, T2>)
constexpr bool operator==(
    const script_result<T1, Policy>& lhs,
    const script_result<T2, Policy>& rhs
) noexcept(noexcept(std::declval<T1>() == std::declval<T2>()))
{
    const bool lhs_has_value = lhs.has_value();
    if(lhs_has_value == rhs.has_value())
    {
        if(lhs_has_value)
            return *lhs == *rhs;
        else
            return lhs.error() == rhs.error();
    }

    return false;
}

template <typename T1, typename T2, script_result_policy Policy>
requires(detail::check_op_cmp<T1, T2>)
constexpr std::partial_ordering operator<=>(
    const script_result<T1, Policy>& lhs,
    const script_result<T2, Policy>& rhs
)
{
    if(lhs.has_value() != rhs.has_value())
        return std::partial_ordering::unordered;
    if(!lhs.has_value())
    {
        return lhs.error() == rhs.error() ?
                   std::partial_ordering::equivalent :
                   std::partial_ordering::unordered;
    }
    return detail::cmp_weak_ord_helper(*lhs, *rhs);
}
} // namespace asbind20

#endif
