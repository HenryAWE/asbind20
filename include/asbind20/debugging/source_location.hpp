/**
 * @file source_location.hpp
 * @author HenryAWE
 * @brief Script source location
 */

#ifndef ASBIND20_DEBUGGING_SOURCE_LOCATION_HPP
#define ASBIND20_DEBUGGING_SOURCE_LOCATION_HPP

#pragma once

#include <string>
#include "../fwd.hpp"
#include "../util/ctxutil.hpp"
#include "../utility.hpp"

namespace asbind20::debugging
{
using stack_level_type = AS_NAMESPACE_QUALIFIER asUINT;

/**
 * @brief Script source location
 *
 * @note The section and function name are not owning! Copy them if you want to use them later.
 */
class script_source_location
{
public:
    using value_type = int;

    constexpr script_source_location() noexcept = default;
    constexpr script_source_location(const script_source_location&) noexcept = default;

    constexpr explicit script_source_location(
        cstring_ref section_name_,
        cstring_ref function_name_ = cstring_ref{},
        value_type line_ = 0,
        value_type column_ = 0
    ) noexcept
        : m_section_name(section_name_),
          m_function_name(function_name_),
          m_line(line_),
          m_column(column_)
    {}

    constexpr explicit script_source_location(
        cstring_ref section_name_,
        value_type line_,
        value_type column_ = 0
    ) noexcept
        : m_section_name(section_name_),
          m_function_name(),
          m_line(line_),
          m_column(column_)
    {}

    script_source_location& operator=(const script_source_location&) noexcept = default;

    [[nodiscard]]
    constexpr cstring_ref section_name() const noexcept
    {
        return m_section_name;
    }

    [[nodiscard]]
    constexpr cstring_ref function_name() const noexcept
    {
        return m_function_name;
    }

    [[nodiscard]]
    constexpr int line() const noexcept
    {
        return m_line;
    }

    [[nodiscard]]
    constexpr int column() const noexcept
    {
        return m_column;
    }

    [[nodiscard]]
    std::string description() const
    {
        if(m_function_name)
        {
            return string_concat(
                m_section_name,
                '(',
                std::to_string(m_line),
                ':',
                std::to_string(m_column),
                "): ",
                m_function_name
            );
        }
        else
        {
            return string_concat(
                m_section_name,
                '(',
                std::to_string(m_line),
                ':',
                std::to_string(m_column),
                ')'
            );
        }
    }

#ifdef ASBIND20_HAS_SCRIPT_FUNCTION_GET_DECLARED_AT

    [[nodiscard]]
    static script_source_location from_function(const_function_reference func)
    {
        script_source_location result{};

        func.GetDeclaredAt(
            &result.m_section_name, &result.m_line, &result.m_column
        );
        result.m_function_name = func.GetName();

        return result;
    }

    [[nodiscard]]
    static script_source_location from_function(const_function_pointer func)
    {
        if(!func) [[unlikely]]
            return {};
        return from_function(*func);
    }

#endif

    [[nodiscard]]
    static script_source_location from_context(
        context_reference ctx,
        stack_level_type stack_level = 0
    )
    {
        script_source_location result{};

        result.m_line = ctx.GetLineNumber(
            stack_level, &result.m_column, &result.m_section_name
        );
        auto* func = ctx.GetFunction(stack_level);
        if(func)
            result.m_function_name = func->GetName();

        return result;
    }

    [[nodiscard]]
    static script_source_location from_context(
        context_pointer ctx,
        stack_level_type stack_level = 0
    )
    {
        if(!ctx) [[unlikely]]
            return {};
        return from_context(*ctx, stack_level);
    }

    [[nodiscard]]
    static script_source_location from_current_context(
        stack_level_type stack_level = 0
    )
    {
        return from_context(current_context(), stack_level);
    }

private:
    cstring_ref m_section_name{};
    cstring_ref m_function_name{};
    int m_line = 0;
    int m_column = 0;
};
} // namespace asbind20::debugging

#endif
