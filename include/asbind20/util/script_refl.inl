#ifndef ASBIND20_UTIL_SCRIPT_REFL_INL
#define ASBIND20_UTIL_SCRIPT_REFL_INL

#pragma once

#include "script_refl.hpp"

namespace asbind20
{
inline auto get_func_param_info(
    const_function_reference func, arg_index_type idx
) -> script_result<script_func_param_info>
{
    script_func_param_info result;
    int r = func.GetParam(
        idx, &result.type_id, &result.flags, &result.name, &result.default_arg
    );
    if(r < 0) [[unlikely]]
        return {bad_script_result, r};

    return script_result{std::move(result), r};
}

inline auto get_func_param_info(
    const_function_pointer func, arg_index_type idx
) -> script_result<script_func_param_info>
{
    if(!func) [[unlikely]]
        return {bad_script_result, AS_NAMESPACE_QUALIFIER asINVALID_ARG};

    return get_func_param_info(*func, idx);
}

inline auto get_func_var_info(
    const_function_reference func, arg_index_type idx
) -> script_result<script_func_var_info>
{
    script_func_var_info result;
    int r = func.GetVar(
        idx, &result.name, &result.type_id
    );
    if(r < 0) [[unlikely]]
        return {bad_script_result, r};

    return script_result{std::move(result), r};
}

inline auto get_func_var_info(
    const_function_pointer func, arg_index_type idx
) -> script_result<script_func_var_info>
{
    if(!func) [[unlikely]]
        return {bad_script_result, AS_NAMESPACE_QUALIFIER asINVALID_ARG};

    return get_func_var_info(*func, idx);
}

inline auto get_global_var_info(
    const_module_reference m, arg_index_type idx
) -> script_result<script_global_var_info>
{
    script_global_var_info result;
    int r = m.GetGlobalVar(
        idx,
        &result.name,
        &result.name_space,
        &result.type_id,
        &result.is_const
    );
    if(r < 0) [[unlikely]]
        return {bad_script_result, r};

    return script_result{std::move(result), r};
}

inline auto get_global_var_info(
    const_module_pointer m, arg_index_type idx
) -> script_result<script_global_var_info>
{
    if(!m) [[unlikely]]
        return {bad_script_result, AS_NAMESPACE_QUALIFIER asINVALID_ARG};

    return get_global_var_info(*m, idx);
}
} // namespace asbind20

#endif
