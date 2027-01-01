#ifndef ASBIND20_UTIL_SCRIPT_REFL_HPP
#define ASBIND20_UTIL_SCRIPT_REFL_HPP

#include <utility>
#include "strutil.hpp"
#include "../fwd.hpp"
#include "../util/script_result.hpp"

namespace asbind20
{
struct script_func_param_info
{
    using flags_type = AS_NAMESPACE_QUALIFIER asDWORD;

    int type_id = AS_NAMESPACE_QUALIFIER asTYPEID_VOID;
    flags_type flags = 0;
    cstring_ref name{};
    cstring_ref default_arg{};
};

/**
 * @brief Gets the information of the parameter at the given index
 *
 * @param func The script function
 * @param idx The index of the parameter
 * @return The parameter information, or an error code if the index is out of range
 */
[[nodiscard]]
inline auto get_func_param_info(
    const_function_reference func, arg_index_type idx
) -> script_result<script_func_param_info>;

/**
 * @brief Gets the information of the parameter at the given index
 *
 * @param func The script function, which can be `nullptr`
 * @param idx The index of the parameter
 * @return The parameter information, or an error code if `func` is `nullptr`
 *         or the index is out of range
 */
[[nodiscard]]
inline auto get_func_param_info(
    const_function_pointer func, arg_index_type idx
) -> script_result<script_func_param_info>;

struct script_func_var_info
{
    cstring_ref name{};
    int type_id = AS_NAMESPACE_QUALIFIER asTYPEID_VOID;
};

/**
 * @brief Gets the information of the local variable at the given index
 *
 * @note The parameters are stored in the variable list as well
 *
 * @param func The script function
 * @param idx The index of the variable
 * @return The variable information, or an error code if the index is out of range
 *         or the function has no script data
 */
[[nodiscard]]
inline auto get_func_var_info(
    const_function_reference func, arg_index_type idx
) -> script_result<script_func_var_info>;

/**
 * @brief Gets the information of the local variable at the given index
 *
 * @note The parameters are stored in the variable list as well
 *
 * @param func The script function, which can be `nullptr`
 * @param idx The index of the variable
 * @return The variable information, or an error code if `func` is `nullptr`,
 *         the index is out of range, or the function has no script data
 */
[[nodiscard]]
inline auto get_func_var_info(
    const_function_pointer func, arg_index_type idx
) -> script_result<script_func_var_info>;

struct script_global_var_info
{
    cstring_ref name{};
    cstring_ref name_space{};
    int type_id = AS_NAMESPACE_QUALIFIER asTYPEID_VOID;
    bool is_const = false;
};

/**
 * @brief Gets the information of the global variable at the given index
 *
 * @param m The script module
 * @param idx The index of the global variable
 * @return The global variable information, or an error code if the index is out of range
 */
[[nodiscard]]
inline auto get_global_var_info(
    const_module_reference m, arg_index_type idx
) -> script_result<script_global_var_info>;

/**
 * @brief Gets the information of the global variable at the given index
 *
 * @param m The script module, which can be `nullptr`
 * @param idx The index of the global variable
 * @return The global variable information, or an error code if `m` is `nullptr`
 *         or the index is out of range
 */
[[nodiscard]]
inline auto get_global_var_info(
    const_module_pointer m, arg_index_type idx
) -> script_result<script_global_var_info>;
} // namespace asbind20

#include "script_refl.inl"

#endif
