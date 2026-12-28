/**
 * @file generic.hpp
 * @author HenryAWE
 * @brief Helpers for generic calling convention
 */

#ifndef ASBIND20_GENERIC_HPP
#define ASBIND20_GENERIC_HPP

#pragma once

#include <algorithm>
#include <functional>
#include "detail/include_as.hpp"
#include "meta.hpp"
#include "type_traits.hpp"
#include "util/unreachable.hpp"

namespace asbind20
{
template <typename T>
struct generic_object_return_type;

template <typename T>
requires(std::is_pointer_v<T>)
struct generic_object_return_type<T>
{
    using type = T;
};

template <typename T>
requires(!std::is_pointer_v<T>)
struct generic_object_return_type<T>
{
    using type = std::add_lvalue_reference_t<T>;
};

/**
 * @brief Get pointer/reference to the object
 *
 * @tparam T Object type, can be a pointer, otherwise the return type will a reference
 */
template <typename T>
auto get_generic_object(generic_reference gen)
    -> typename generic_object_return_type<T>::type;

template <typename T>
auto get_generic_object(generic_pointer gen)
    -> typename generic_object_return_type<T>::type;

template <typename T>
auto get_generic_auxiliary(const_generic_reference gen)
    -> typename generic_object_return_type<T>::type;

template <typename T>
auto get_generic_auxiliary(const_generic_pointer gen)
    -> typename generic_object_return_type<T>::type;

/**
 * @brief Get the hidden type information argument for template classes
 */
inline typeinfo_pointer get_generic_typeinfo(
    generic_reference gen, arg_index_type idx = 0
);

inline typeinfo_pointer get_generic_typeinfo(
    generic_pointer gen, arg_index_type idx = 0
);

template <typename T>
T get_generic_arg(
    generic_reference gen,
    arg_index_type idx
);

template <typename T>
T get_generic_arg(
    generic_pointer gen,
    arg_index_type idx
);

template <typename Return>
int set_generic_return(
    generic_reference gen,
    std::type_identity_t<Return>&& ret
);

template <typename Return>
int set_generic_return(
    generic_pointer gen,
    std::type_identity_t<Return>&& ret
);

/**
 * @brief Set generic return value by invocation result
 *
 * @note Use this function instead of directly using the `set_generic_return` for non-moveable types.
 *       This function will try to use NRVO for non-moveable types.
 *
 * @tparam Return Return type
 *
 * @param gen The interface for the generic calling convention
 * @param fn Function to invoke
 * @param args Arguments for the function
 */
template <typename Return, typename Fn, typename... Args>
int set_generic_return_by(
    generic_reference gen,
    Fn&& fn,
    Args&&... args
);

template <typename Return, typename Fn, typename... Args>
int set_generic_return_by(
    generic_pointer gen,
    Fn&& fn,
    Args&&... args
);

/**
 * @brief Get the `this` pointer based on calling convention of wrapped function
 *
 * @tparam FunctionType The function signature of wrapped function
 * @tparam CallConv Calling convention of original function, must support `this` pointer
 *
 * @note For `asCALL_THISCALL_OBJFIRST/LAST`, this function will return `this` for the `OBJFIRST/LAST`.
 *       Please use the `get_generic_auxiliary` for the auxiliary pointer. @sa get_generic_auxiliary
 */
template <
    typename FunctionType,
    AS_NAMESPACE_QUALIFIER asECallConvTypes CallConv>
decltype(auto) get_generic_this(
    generic_reference gen
);

template <
    typename FunctionType,
    AS_NAMESPACE_QUALIFIER asECallConvTypes CallConv>
decltype(auto) get_generic_this(
    generic_pointer gen
);

} // namespace asbind20

#include "generic.inl"

#endif
