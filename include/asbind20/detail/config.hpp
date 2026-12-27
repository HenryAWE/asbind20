/**
 * @file detail/config.hpp
 * @author HenryAWE
 * @brief Compile-time config
 */

#ifndef ASBIND20_DETAIL_CONFIG_HPP
#define ASBIND20_DETAIL_CONFIG_HPP

#pragma once

#include <cassert>
#include <version>
#include "include_as.hpp"

#ifndef __cpp_exceptions
#    ifndef ASBIND20_NO_EXCEPTIONS
#        define ASBIND20_NO_EXCEPTIONS 1
#    endif
#endif

#ifndef ASBIND20_ASSERT
#    define ASBIND20_ASSERT(x) assert(x)
#endif

#if defined(_WIN32) && !defined(_WIN64)
#    define ASBIND20_HAS_STANDALONE_STDCALL
#    define ASBIND20_CDECL   __cdecl
#    define ASBIND20_STDCALL __stdcall
#else
// placeholder
#    define ASBIND20_CDECL
#    define ASBIND20_STDCALL
#endif

#if defined(__clang__) || defined(__GNUC__)
#    define ASBIND20_COLD_FUNC [[gnu::cold]]
#else
#    define ASBIND20_COLD_FUNC
#endif

#ifdef __cpp_lib_format
#    define ASBIND20_HAS_LIB_FORMAT __cpp_lib_format
#endif

#ifdef __cpp_lib_ranges
#    define ASBIND20_HAS_LIB_RANGES __cpp_lib_ranges
#endif

#ifdef __cpp_lib_expected
#    define ASBIND20_HAS_LIB_EXPECTED __cpp_lib_expected
#endif

#ifdef __cpp_lib_reflection
#    define ASBIND20_HAS_LIB_REFLECTION __cpp_lib_reflection
#endif

// Selected formatting backend
#if defined(ASBIND20_USE_FMTLIB)
#    define ASBIND20_FORMATTER_BACKEND_FMT
#elif defined(ASBIND20_HAS_LIB_FORMAT)
#    define ASBIND20_FORMATTER_BACKEND_STD
#endif

#if ANGELSCRIPT_VERSION >= 23800
// AngelScript 2.38+ supports retrieving string factory from engine
// via asIScriptEngine::GetStringFactory
#    define ASBIND20_HAS_GET_STRING_FACTORY
// asIScriptEngine::GetMessageCallback
#    define ASBIND20_HAS_GET_MESSAGE_CALLBACK
// `foreach` loop in script
#    define ASBIND20_HAS_AS_FOREACH
// Getting function declaration location
#    define ASBIND20_HAS_SCRIPT_FUNCTION_GET_DECLARED_AT
#endif

#if ANGELSCRIPT_VERSION >= 23900
#    define ASBIND20_HAS_SCRIPT_ENUM_UNDERLYING_TYPE
#    define ASBIND20_HAS_THISCALL_OBJ_FOR_REF_BEHAVIOURS
#endif

#endif
