/**
 * @file container/options.hpp
 * @author HenryAWE
 * @brief Container options for customization
 */

#ifndef ASBIND20_CONTAINER_OPTIONS_HPP
#define ASBIND20_CONTAINER_OPTIONS_HPP

#pragma once

#include <concepts>
#include "../fwd.hpp"

namespace asbind20::container
{
/**
 * @brief Concept of type information policies
 */
template <typename T>
concept typeinfo_policy = requires(
    typeinfo_pointer ti, const_typeinfo_pointer cti
) {
    typename T::typeinfo_policy_tag;
    { T::get_type_info(ti) } -> std::same_as<typeinfo_pointer>;
    { T::get_type_id(cti) } -> std::same_as<script_type_id_type>;
};

/**
 * @defgroup TypeInfoPolicies Policies for how containers deal with the type information
 */
///@{

/**
 * @brief The type information itself is for the element
 */
struct typeinfo_identity
{
    using typeinfo_policy_tag = void;

    [[nodiscard]]
    static typeinfo_pointer get_type_info(typeinfo_pointer ti)
    {
        return ti;
    }

    [[nodiscard]]
    static script_type_id_type get_type_id(const_typeinfo_reference ti)
    {
        return ti.GetTypeId();
    }

    [[nodiscard]]
    static script_type_id_type get_type_id(const_typeinfo_pointer ti)
    {
        if(!ti) [[unlikely]]
            return AS_NAMESPACE_QUALIFIER asINVALID_ARG;
        return get_type_id(*ti);
    }
};

/**
 * @brief The subtype of type information is for the element
 *
 * @tparam Idx Index of the subtype
 */
template <arg_index_type Idx>
struct typeinfo_subtype :
    public std::integral_constant<arg_index_type, Idx>
{
    using typeinfo_policy_tag = void;

    [[nodiscard]]
    static typeinfo_pointer get_type_info(typeinfo_pointer ti)
    {
        if(!ti) [[unlikely]]
            return nullptr;
        return ti->GetSubType(Idx);
    }

    [[nodiscard]]
    static script_type_id_type get_type_id(const_typeinfo_reference ti)
    {
        return ti.GetSubTypeId(Idx);
    }

    [[nodiscard]]
    static script_type_id_type get_type_id(const_typeinfo_pointer ti)
    {
        if(!ti) [[unlikely]]
            return AS_NAMESPACE_QUALIFIER asINVALID_ARG;
        return get_type_id(*ti);
    }
};

/// @}
} // namespace asbind20::container

#endif
