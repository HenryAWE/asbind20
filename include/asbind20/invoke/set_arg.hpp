#ifndef ASBIND20_INVOKE_SET_ARG_HPP
#define ASBIND20_INVOKE_SET_ARG_HPP

#include "../fwd.hpp"
#include "../type_traits.hpp"

namespace asbind20
{
template <typename T>
int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    std::reference_wrapper<T> ref
);

template <std::integral T>
int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    const T& val
);

template <typename Enum>
requires std::is_enum_v<Enum>
int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    Enum val
);

template <std::floating_point T>
int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    const T& val
);

inline int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    void* obj
);

inline int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    const void* obj
);

inline int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    object_pointer obj
);

inline int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    const_object_pointer obj
);

template <typename Class>
requires std::is_class_v<std::remove_cvref_t<Class>>
int set_script_arg(
    context_reference ctx,
    arg_index_type idx,
    Class&& obj
);

/**
 * @brief Apply a tuple to script context as arguments
 *
 * @param ctx Script context. The script function must be prepared.
 * @param tp Tuple of arguments
 */
template <typename Tuple>
void apply_script_args(context_reference ctx, Tuple&& tp);

inline int set_script_object(
    context_reference ctx, const void* obj
);

template <script_object_handle Object>
int set_script_object(
    context_reference ctx, Object&& obj
);

/**
 * @brief Pointer overloads of `set_script_arg`
 *
 * These overloads forward to the reference versions.
 * The context pointer should not be null.
 */
/// @{

template <typename T>
int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    std::reference_wrapper<T> ref
);

template <std::integral T>
int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    const T& val
);

template <typename Enum>
requires std::is_enum_v<Enum>
int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    Enum val
);

template <std::floating_point T>
int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    T val
);

inline int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    void* obj
);

inline int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    const void* obj
);

inline int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    object_pointer obj
);

inline int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    const_object_pointer obj
);

template <typename Class>
requires std::is_class_v<std::remove_cvref_t<Class>>
int set_script_arg(
    context_pointer ctx,
    arg_index_type idx,
    Class&& obj
);

template <typename Tuple>
void apply_script_args(
    context_pointer ctx, Tuple&& tp
);

inline int set_script_object(
    context_pointer ctx, const void* obj
);

template <script_object_handle Object>
int set_script_object(
    context_pointer ctx, Object&& obj
);

/// @}
} // namespace asbind20

#include "set_arg.inl"

#endif
