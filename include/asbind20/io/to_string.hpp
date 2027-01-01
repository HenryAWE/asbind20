/**
 * @file io/to_string.hpp
 * @author HenryAWE
 * @brief Helpers for easily converting some AngelScript library type to string
 */

#ifndef ASBIND20_IO_TO_STRING_HPP
#define ASBIND20_IO_TO_STRING_HPP

#pragma once

#include <string>
#include <string_view>
#include "../fwd.hpp"

namespace asbind20
{
/**
 * @brief Convert context state enum to string
 *
 * @param state Context state
 * @return String representation of the state.
 *         If the state value is invalid, the result will be `"asEContextState({state})"`,
 *         e.g. `"asEContextState(-1)"`.
 */
[[nodiscard]]
inline std::string to_string(AS_NAMESPACE_QUALIFIER asEContextState state);

[[nodiscard]]
inline std::wstring to_wstring(AS_NAMESPACE_QUALIFIER asEContextState state);

/**
 * @brief Convert return code to string
 *
 * @param ret Return code
 * @return String representation of the return code.
 *         If the value is invalid, the result will be `"asERetCodes({ret})"`,
 *         e.g. `"asERetCodes(1)"`.
 */
[[nodiscard]]
inline std::string to_string(AS_NAMESPACE_QUALIFIER asERetCodes ret);

[[nodiscard]]
inline std::wstring to_wstring(AS_NAMESPACE_QUALIFIER asERetCodes ret);

[[nodiscard]]
inline std::string to_string(AS_NAMESPACE_QUALIFIER asEMsgType msg_type);

[[nodiscard]]
inline std::wstring to_wstring(AS_NAMESPACE_QUALIFIER asEMsgType msg_type);

[[nodiscard]]
inline std::string to_string(AS_NAMESPACE_QUALIFIER asETokenClass tc);

[[nodiscard]]
inline std::wstring to_wstring(AS_NAMESPACE_QUALIFIER asETokenClass tc);

/**
 * @brief Convert engine property enum to string
 *
 * @param prop Engine property
 * @return String representation of the property.
 *         If the value is invalid, the result will be `"asEEngineProp({prop})"`,
 *         e.g. `"asEEngineProp(-1)"`.
 */
[[nodiscard]]
inline std::string to_string(AS_NAMESPACE_QUALIFIER asEEngineProp prop);

[[nodiscard]]
inline std::wstring to_wstring(AS_NAMESPACE_QUALIFIER asEEngineProp prop);
} // namespace asbind20

#include "to_string.inl"

#endif
