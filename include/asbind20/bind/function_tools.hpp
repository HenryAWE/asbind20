#ifndef ASBIND20_BIND_FUNCTION_TOOLS_HPP
#define ASBIND20_BIND_FUNCTION_TOOLS_HPP

#include <functional>
#include "genfunc.hpp"
#include "../meta.hpp"

namespace asbind20::fn_tools
{
namespace detail
{
    using namespace asbind20::detail;

    template <auto Fn>
    class ctor_fn_wrapper
    {
        using traits = function_traits<std::decay_t<decltype(Fn)>>;

        template <typename Class, typename... Args>
        static void do_construct(void* mem, Args&&... args)
        {
            new(mem) Class(std::invoke(Fn, std::forward<Args>(args)...));
        }

        template <typename Class, typename... Args>
        static void impl_cdecl_objfirst(void* mem, Args... args)
        {
            do_construct<Class>(mem, args...);
        }

        template <typename Class, typename... Args>
        static void impl_generic(generic_pointer gen)
        {
            using args_tuple = std::tuple<Args...>;
            [&]<std::size_t... Is>(std::index_sequence<Is...>)
            {
                void* mem = gen->GetObject();
                do_construct<Class>(
                    mem,
                    get_generic_arg<std::tuple_element_t<Is, args_tuple>>(
                        gen, static_cast<arg_index_type>(Is)
                    )...
                );
            }(std::make_index_sequence<sizeof...(Args)>{});
        }

    public:
        template <
            typename Class,
            call_conv_type CallConv>
        static constexpr auto generate() noexcept
        {
            using args_tuple = typename traits::args_tuple;

            return []<std::size_t... Is>(std::index_sequence<Is...>)
            {
                if constexpr(CallConv == AS_NAMESPACE_QUALIFIER asCALL_GENERIC)
                    return &impl_generic<Class, std::tuple_element_t<Is, args_tuple>...>;
                else
                    return &impl_cdecl_objfirst<Class, std::tuple_element_t<Is, args_tuple>...>;
            }(std::make_index_sequence<traits::arg_count_v>{});
        }
    };
} // namespace detail

/**
 * @brief Wrap a function returning a class instance into a constructor function
 *
 * The generated wrapper constructs the object in the memory provided by
 * AngelScript using the value returned by `Fn`, i.e.,
 * `new(mem) Class(std::invoke(Fn, args...))`.
 *
 * The wrapper produced by this function is accepted by the
 * `constructor_function()` family of the value class binding generator.
 *
 * @tparam Fn Function (pointer) returning the class being registered
 */
template <auto Fn>
constexpr auto as_ctor_fn() noexcept
{
    return detail::ctor_fn_wrapper<Fn>{};
}

namespace detail
{
    template <typename Return, auto Fn>
    class map_ret_wrapper;

    template <typename Return, auto Fn>
    requires(!std::is_member_function_pointer_v<decltype(Fn)>)
    class map_ret_wrapper<Return, Fn>
    {
        using traits = function_traits<std::decay_t<decltype(Fn)>>;

        template <typename... Args>
        static Return do_invoke(Args&&... args)
        {
            if constexpr(std::is_void_v<Return>)
                std::invoke(Fn, std::forward<Args>(args)...);
            else
                return Return(std::invoke(Fn, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static Return impl_native(Args... args)
        {
            return do_invoke(args...);
        }

        template <typename ArgsTuple>
        static void impl_generic(generic_pointer gen)
        {
            if constexpr(std::is_void_v<Return>)
            {
                apply_generic<ArgsTuple>(Fn, gen);
            }
            else
            {
                set_generic_return<Return>(
                    gen, static_cast<Return>(apply_generic<ArgsTuple>(Fn, gen))
                );
            }
        }

    public:
        using wrapped_function_tag = void;

        template <call_conv_type CallConv>
        static constexpr auto generate() noexcept
        {
            if constexpr(CallConv == AS_NAMESPACE_QUALIFIER asCALL_GENERIC)
            {
                return &impl_generic<typename traits::args_tuple>;
            }
            else
            {
                using args_tuple = typename traits::args_tuple;
                return []<std::size_t... Is>(std::index_sequence<Is...>)
                {
                    return &impl_native<std::tuple_element_t<Is, args_tuple>...>;
                }(std::make_index_sequence<traits::arg_count_v>{});
            }
        }
    };

    template <typename Return, auto Fn>
    requires(std::is_member_function_pointer_v<decltype(Fn)>)
    class map_ret_wrapper<Return, Fn>
    {
        using traits = function_traits<std::decay_t<decltype(Fn)>>;
        using class_type = typename traits::class_type;

        template <typename... Args>
        static Return do_invoke(class_type* obj, Args&&... args)
        {
            if constexpr(std::is_void_v<Return>)
                std::invoke(Fn, obj, std::forward<Args>(args)...);
            else
                return Return(std::invoke(Fn, obj, std::forward<Args>(args)...));
        }

        template <typename... Args>
        static Return impl_objfirst(void* obj, Args... args)
        {
            return do_invoke(static_cast<class_type*>(obj), args...);
        }

        template <typename ArgsTuple>
        static void impl_generic(generic_pointer gen)
        {
            auto* this_ = get_generic_object<class_type*>(gen);
            if constexpr(std::is_void_v<Return>)
            {
                apply_generic<ArgsTuple>(Fn, this_, gen);
            }
            else
            {
                set_generic_return<Return>(
                    gen,
                    static_cast<Return>(apply_generic<ArgsTuple>(Fn, this_, gen))
                );
            }
        }

    public:
        using wrapped_function_tag = void;

        template <call_conv_type CallConv>
        static constexpr auto generate() noexcept
        {
            using args_tuple = typename traits::args_tuple;

            if constexpr(CallConv == AS_NAMESPACE_QUALIFIER asCALL_GENERIC)
            {
                return &impl_generic<args_tuple>;
            }
            else // asCALL_CDECL_OBJFIRST
            {
                static_assert(
                    CallConv == AS_NAMESPACE_QUALIFIER asCALL_CDECL_OBJFIRST,
                    "Invalid calling convention"
                );
                return []<std::size_t... Is>(std::index_sequence<Is...>)
                {
                    return &impl_objfirst<std::tuple_element_t<Is, args_tuple>...>;
                }(std::make_index_sequence<traits::arg_count_v>{});
            }
        }
    };
} // namespace detail

/**
 * @brief Concept of function wrappers generated by `fn_tools`
 */
template <typename T>
concept wrapped_function = requires() {
    typename T::wrapped_function_tag;
};

/**
 * @brief Wrap a function or member function so that its return value is converted to `Return`
 *
 * If `Return` is `void`, the return value of `Fn` is discarded (and any
 * temporary is destroyed normally).
 *
 * The wrapper produced by this function is accepted by the `function()`
 * interfaces of `global` and the `method()` interfaces of class binding
 * generators.
 *
 * @tparam Return Return type expected by the script declaration
 * @tparam Fn Function or member function (pointer) to wrap
 */
template <typename Return, auto Fn>
constexpr auto map_ret(fp_wrapper<Fn> = {})
{
    return detail::map_ret_wrapper<Return, Fn>{};
}
} // namespace asbind20::fn_tools

#endif
