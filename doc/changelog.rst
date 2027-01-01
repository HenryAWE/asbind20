Changelog
=========

Changelog since version 1.5.0.

2.2.0
-----

Update
~~~~~~

- Add an optional `{fmt}` backend for formatting APIs.
  User can define ``ASBIND20_USE_FMTLIB`` to enable it. The default backend is still ``std::format`` if available.
- ``namespace asbind20::compat`` changed to ``namespace asbind20::inline compat``.
- Tools for easily printing script enum names.

- Update the experimental support on C++26 static reflection.

- Minor enhancements on ``constexpr``.

Bug fix
~~~~~~~

- Fix crash in ``with_cstr`` caused by empty string view.
- Fix multiple use-after-free.
- Fix missing reference interfaces.
- Fix wrong type name in ``primitive_type_of``.

2.1.1
-----

2026-10-8

Update
~~~~~~

- Better operator support.
- ``factory_function()`` now supports lambda.
- APIs for formatting log messages.
- Update source location support.

Bug fix
~~~~~~~

- Make more interfaces accept reference.

2.1.0
-----

2026-9-27

Breaking Change
~~~~~~~~~~~~~~~

- The customization points in ``type_traits`` (``set_arg``, ``set_script_arg`` and
  ``get_return``) now receive both ``context_reference`` and ``context_pointer``.
  Old interfaces are kept for compatibility with existing user-defined specializations.

- ``script_invoke_result<T&>::value_or`` now returns a copy of ``T`` instead of a
  reference to it, matching the value semantics of the primary template.

- The RAII helpers (``script_object``, ``script_context``, ``shared_script_engine``,
  ``script_typeinfo``, ``lockable_shared_bool``, ``script_function`` and
  ``script_method``) are now implemented on top of the new
  ``shared_script_object_interface``. They are copyable, and copying one of them
  shares the ownership by increasing the reference count, whereas ``script_object``
  used to be move-only.

- The RAII helpers no longer convert to the underlying raw pointer implicitly.
  Call ``get()`` instead:

  .. code-block:: c++

    auto engine = asbind20::make_script_engine();

    // Before
    asIScriptEngine* raw = engine;
    // Now
    asIScriptEngine* raw = engine.get();

  Boolean tests and comparison with a raw pointer keep working, because the helpers
  provide an explicit ``operator bool`` and comparison operators instead of relying
  on the implicit conversion:

  .. code-block:: c++

    // Still valid
    if(engine) { /* ... */ }
    if(ctx->GetEngine() == engine) { /* ... */ }
    if(engine == nullptr) { /* ... */ }

    // Still valid for script_object, script_context, shared_script_engine, etc.
    if(script_obj) { /* ... */ }

  Note that passing a helper where a raw pointer is expected does not transfer the
  ownership. The interfaces which take an engine accept the helpers directly, so most
  call sites do not need ``get()`` at all. See the update note below.

- Taking over an already owned reference now uses the ``asbind20::adopt_object`` tag instead
  of ``std::in_place_t``:

  .. code-block:: c++

    // Before
    script_function<void> f(std::in_place, func);
    // Now
    script_function<void> f(adopt_object, func);

- ``target()`` of the script function wrappers is deprecated in favor of ``get()``.
  The old name still works, but it triggers a ``[[deprecated]]`` warning.

Update
~~~~~~

- More utilities.

- Some interfaces now have overloads taking reference as parameter.

- The interfaces taking an engine now have overloads accepting the RAII helpers
  (``script_engine`` and ``shared_script_engine``) directly, so they can be passed
  without calling ``get()``.

  User code which passes a helper to its own functions taking a raw pointer should
  call ``get()`` explicitly, as described in the breaking change above.

- ``script_engine`` now has an explicit ``operator bool``.

- The stream output operator of ``shared_script_object_interface`` now takes the helper
  by const reference, so the helpers sharing the ownership of an entity can be printed
  as well, e.g. when GTest/GMock reports a failed assertion.

- Bring back GCC 12 support.

- More debugging tools.

- (Experimental) Partially support C++26 static reflection.
  Currently only GCC 16 has this support. You can easily bind global functions and properties via reflection.

- Support debug version of AngelScript library (``asGetLibraryVersion()`` returns something like ``2.38.0 DEBUG``).

- Support C++ extended floating-point types like ``std::float16_t``.

- Update compatibility across different AngelScript versions, including the 2.39 WIP.

- ``script_element_comparator`` no longer holds ownership of the script functions,
  avoiding dangling references.

- The main interfaces for invoking scripts now take ``context_reference`` instead
  of ``context_pointer``:

  - ``set_script_arg``
  - ``set_script_object``
  - ``apply_script_args``
  - ``script_invoke``
  - ``operator()`` of ``script_function``, ``script_function_ref``,
    ``script_method`` and ``script_method_ref``

  The previous ``context_pointer`` overloads are kept as forwarding versions that
  assert on a null context, so existing call sites passing a pointer still work.

- Make ``asbind20::library_version()`` informative.

Bug fix
~~~~~~~

- Miscellaneous fix.

- Fix a `set_script_arg` bug when the user passes built-in 128-bit integers as an argument.

- Fix a reference leak when moving between two RAII helpers which already hold the
  same entity, e.g. ``a = std::move(b)`` where ``a`` and ``b`` refer to the same
  object. The reference owned by the source helper used to be dropped without
  being taken over, so it was never released. ``script_typeinfo`` was affected,
  and the shared implementation no longer has this problem for any of the
  helpers.

2.0.1
-----

2026-6-12

Bug fix
~~~~~~~

- Add missing interfaces for binding generator.

- Fix compilation error.

2.0.0
-----

2026-5-31

First major update after the initial stable version.

This version is introducing many breaking changes and new features.
If you want stability, please consider using 1.8 or waiting for 2.1.

Update
~~~~~~

- Official macOS (Apple Clang) support.

- The library can be compiled with exceptions disabled (``-fno-exceptions`` or ``/EHs-c-``).

  The interfaces depending on exceptions will be redirected to an error handling macro defined by the user.
  Its default behaviour is calling ``std::terminate`` immediately.

- (Experimental) Listener for customizing error handling or recording registered entities.

- Wrapper of AngelScript memory APIs (``script_allocator``) now can be used in constant evaluation.
  It will automatically fallback to constexpr allocation under this situation.

- Merge the extension library and core library, dropping parts that is not customizable (see the Breaking Change part below).

  Now, the library is **completely header-only**.

- Add more tools for implementing script debugging functionality.
- Update I/O module to support formatting script types when ``<format>`` header is available.
  It also provides tools for quick integration with other formatting library like {fmt}.

- Unify implementation of binding generators to make the codebase easier to maintain.

- Decouple binding generator interfaces with complex AngelScript calling conventions

- Tools for comparing script objects.

- Enable CMake script to use local external package for developing offline.

- Update compatibility with AngelScript 2.39 WIP.

- Compile-time validation for signatures of behaviours, callbacks, etc.
  You can disable it by defining macro ``ASBIND20_CONFIG_NO_COMPILE_TIME_CHECKS``.

- Update RAII helpers.

- Now binding generators allow appending to existing types.

Breaking Change
~~~~~~~~~~~~~~~

- String tools and compressed pair are moved into the namespace ``asbind20::util``.
- ``as_allocator`` is renamed to ``script_allocator``.
- **Extension library is removed**.

  Since asbind20 originated from a submodule of a personal project, many of the extensions were built for a private repository.
  I decided to migrate them to a separate open-source library in the future.
  Some of the extensions, like string extraction helper and section loader, are merged into the core library.

- Use ``asbind20::objfirst`` / ``objlast`` to specify the position of object pointer/reference,
  if you want to specify them explicitly,
  instead of dealing with underlying calling convention details of AngelScript.

- Redesign lock wrapper to fit common C++ paradigm for shared lock.

- Now message callback and exception translator are registered by global functions,
  instead of ``asbind20::global``.

Bug fix
~~~~~~~

- Fix issue when building with Unreal Engine 5 (PR #50 by ThaiNhatMinh)

1.8.0
-----

2025-10-29

Update
~~~~~~

- ``script_invoke_result`` no longer stores the result inside it,
  now it will get the result when user needs it (lazy evaluation).

  According to benchmarks, this has the same performance as the handwritten code retrieving values from AS interfaces directly.
  It is even slightly faster than the plain handwritten code in some situation.
  Compared to handwritten implementation, the implementation from previous version is slower about 1% ~ 3%,
  and even worse when returning a value type with expensive copy construction, such as a string with extremely huge content.

- Experimental support for enum with custom underlying type in AngelScript 2.39 WIP.
- Utility for quickly implementing conversion rules for enums with underlying type other than ``int`` such as ``std::byte``.

- Experimental support for script ``foreach``.

- ``script_invoke_result`` now supports ``operator->`` for pointer type,
  which is useful for accessing members of returned reference types.

- Expose ``get_context_result`` for easily retrieving result from context.

- Add member function ``value_or`` for ``script_invoke_result``.

- ``script_invoke_result`` can be converted to ``std::optional``.
- ``script_invoke_result`` can be converted to ``std::expected`` if C++23 is available.

- Backport to support Clang 15 toolchain.

- More utilities.

- Intermediate interfaces for creating generic wrappers have all moved into the internal namespace,
  in order to not confuse the users.

Bug fix
~~~~~~~

- Fix error caused by generated default/copy constructor when registering a C array (``type[size]``) as value type.

Breaking Change
~~~~~~~~~~~~~~~

- Due to the new lazy evaluation implementation of ``script_invoke_result``,
  it now can only be returned by script invocation tool.
  User cannot calls its constructor by value directly,
  e.g., returning a placeholder value when script failed.

  Please consider converting the code style described above to use ``std::optional`` (or ``std::expected`` if C++23 is available).

Documentation
~~~~~~~~~~~~~

- Add Chinese README

1.7.1
-----

2025-8-7

Update
~~~~~~

- Update compatibility with AngelScript 2.38.0.
- Mark more pointers in parameter list by ``const``.
- Add CMake flag for controlling the warning-as-error compiler flag during development and test.
- Add test for clang-cl (Clang with MSVC-like interfaces) support.
- Add nightly test for checking compatibility of asbind20 with the latest WIP version of AngelScript.
- Add benchmarks for finding performance issues during development.

Bug fix
~~~~~~~

- Add some missing utility interfaces for RAII helpers.

Documentation
~~~~~~~~~~~~~

- Update and clarify.
- Fix typo.

1.7.0
-----

2025-7-19

Update
~~~~~~

- Fully support of x86 (32bit) Windows platform, including special treatment for ``__stdcall``.
- Binding generator for reference type no longer requires the registered type to be complete type.
- Policy for converting script initialization list for constructors accepting ``std::from_range(_t)`` when C++23 is enabled.

Breaking Change
~~~~~~~~~~~~~~~

- Redesign interfaces of ``container::single`` to reduce some surprising behaviours.
  For example, the destructor won't clean the data, you need to call another function for releasing the data.

Bug fix
~~~~~~~

- Fix mismatched declaration in array extension that may cause crash on x86 platform.
- Fix CMake error when configuring with Clang 19 toolchain.

Documentation
~~~~~~~~~~~~~

- Add information about using asbind20 in XMake projects.

Removed
~~~~~~~

- GCC 12 support is dropped due to too many workarounds. Please use GCC 13 or newer.

1.6.0
-----

2025-6-14

Update
~~~~~~

- Helper for registering modulo operator.
- Composite property support.
- Composite methods support including generic wrapper with or without variable types.
- Official arm64 support. Previously, it works theoretically but not actually tested.
- New tools for managing script function without increasing its reference count.
  It's useful when the programmer has deep understanding about the lifetime and want to write zero overhead code.
- Adjust file structure for maintenance.
- Slightly optimize memory usage of ``small_vector``.

Breaking Change
~~~~~~~~~~~~~~~

- Removed ``script_function_base``. Use ``script_function<void>`` instead.
- ``asbind20::meta::compressed_pair`` changed to ``asbind20::compressed_pair``
- ``asbind20::meta::overloaded`` changed to ``asbind20::overloaded``

Bug fix
~~~~~~~

- Update compatibility with ``string_view`` of binding generators.
- Fix compilation error when using an integer bigger than 8 bytes,
  such as ``__int128`` extension provided by Clang and GCC.

Documentation
~~~~~~~~~~~~~

- Fix typo and wrong link.
- Fix highlight script for AngelScript.
- Add entrance for extension library for future update. (Currently, the documents of extensions are still incomplete)

Deprecated
~~~~~~~~~~

- Support of GCC 12 will be dropped in the next release, because it requires too many workarounds. Please use GCC 13 or newer.

1.5.2
-----

2025-5-13

Update
~~~~~~

Complete support of using AngelScript interfaces within ``AngelScript::`` namespace. (Thanks `GitHub @sashi0034 <https://github.com/sashi0034>`_)

1.5.1
-----

2025-4-21

Update
~~~~~~

- Some interfaces  of ``container::single`` will return a ``bool`` value for checking result

Bug fix
~~~~~~~

- Exception guarantee for ``notify_gc`` policy
- Exception guarantee for ``small_vector``
- Fix memory leaks if any exception occurs in generated constructors / factories

1.5.0
-----

2025-3-31

What's New
~~~~~~~~~~

Core Library
^^^^^^^^^^^^

- New tools for binding complex operator overloads
- Interfaces of binding generator now all take ``std::string`` / ``std::string_view`` instead of ``const char*`` for convenience and consistency
- Tools for multithreading with AngelScript
- New tool named ``overload_cast`` for choosing desired overloaded functions

Extension Library
^^^^^^^^^^^^^^^^^

First stable version of extension library released!

Please check the comment in source code of extension for their documentation.
Full documentation for extension library is coming soon.

Documentation
~~~~~~~~~~~~~

Rewrite and migrate to Read the Docs.

Bug Fix
~~~~~~~

- Generic wrapper may crash when returning some kinds of value type by value
- Fix several bugs in ``small_vector``
