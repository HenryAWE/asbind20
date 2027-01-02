.. _configuration:

Configuration
=============

Configuration macros must be defined before including any asbind20 header,
either as compiler definitions (e.g. ``-D...``) or with ``#define`` before the
``#include`` directive.

User-Configurable Macros
------------------------

.. list-table::
  :widths: 35 65
  :header-rows: 1

  * - Macro
    - Description

  * - ``ASBIND20_USE_FMTLIB``
    - Use `{fmt} <https://fmt.dev/>`_ instead of ``<format>`` as the formatting
      backend. See :doc:`formatting` for details. The CMake option
      ``asbind_use_fmtlib`` defines this macro and links ``fmt::fmt``.

  * - ``ASBIND20_NO_EXCEPTIONS``
    - Replace C++ exceptions with a non-throwing error handling fallback.
      This macro is defined automatically when the compiler does not support
      exceptions (e.g. ``-fno-exceptions`` or ``/EHs-c-``). It can also be
      defined manually to use the fallback in a build with exceptions enabled.
      See :ref:`custom-exception-handling` below.

  * - ``ASBIND20_CUSTOM_ON_EXCEPTION``
    - Used together with ``ASBIND20_NO_EXCEPTIONS``. When defined, the library
      calls the user-provided ``asbind20::on_exception`` function template
      before terminating instead of calling ``std::terminate()`` directly.
      See :ref:`custom-exception-handling` below.

  * - ``ASBIND20_ASSERT(x)``
    - The assertion macro used for precondition and consistency checks,
      defaulting to ``assert(x)``. Define it to use a custom assertion handler.

  * - ``ASBIND20_CONFIG_NO_COMPILE_TIME_CHECKS``
    - Disable the compile-time signature validation performed by
      ``static_assert`` (for example, for registered methods, callbacks and
      message callbacks). Invalid signatures may then compile and fail at
      runtime instead. This state is reported by ``asbind20::library_version()``
      as ``NO_COMPTIME_CHECKS``.

  * - ``ASBIND20_CONFIG_NO_THROW_ON_BAD_BINDING``
    - Do not throw exceptions when a binding operation fails; for example,
      listener callbacks no longer throw ``std::system_error`` for a negative
      AngelScript result code, and passing a null engine to a binding generator
      asserts instead of throwing ``std::invalid_argument``.
      This state is reported by ``asbind20::library_version()`` as
      ``NO_RUNTIME_BIND_CHECKS``. See also the listener API in
      :doc:`aux_interface`.

  * - ``ASBIND20_CONFIG_NO_APPEND_CHECK``
    - Disable the runtime consistency checks performed when appending to an
      existing type (e.g. appending to a value type with ``ref_class``). See
      :doc:`aux_interface` for the appending mechanism.

  * - ``ASBIND20_CONFIG_NO_STD_FORMATTER``
    - When the standard ``<format>`` backend is selected, do not register
      ``std::formatter`` specializations for asbind20 types and AngelScript
      enumerators. Internal formatting (such as ``to_string`` and formatted
      logging) still works. This is useful when you want to define your own
      ``std::formatter`` specializations or avoid conflicts.

.. note::
    Other macros starting with ``ASBIND20_HAS_`` are feature-detection macros
    defined by asbind20 (for example ``ASBIND20_HAS_FORMAT_LIBRARY`` and
    ``ASBIND20_HAS_CONTAINERS_RANGES``) and should not be defined by the user.

.. _custom-exception-handling:

Custom Exception Handling
-------------------------

By default, asbind20 reports runtime errors by throwing C++ exceptions, for
example when registering an entity fails or an invalid argument is passed to
a binding generator.

When exceptions are disabled, ``ASBIND20_NO_EXCEPTIONS`` is defined
automatically and the internal error handling path does not throw. Instead it
performs the following fallback:

- If ``ASBIND20_CUSTOM_ON_EXCEPTION`` is **not** defined, ``std::terminate()``
  is called.
- If ``ASBIND20_CUSTOM_ON_EXCEPTION`` **is** defined, the library calls
  ``asbind20::on_exception<Exception>(args...)`` and then still calls
  ``std::terminate()``.

``on_exception`` is declared in ``asbind20`` (see
``<asbind20/detail/err_handler.hpp>``) as:

.. code-block:: c++

    namespace asbind20
    {
        template <typename Exception, typename... Args>
        void on_exception(Args&&... args);
    }

To customize it, define ``ASBIND20_CUSTOM_ON_EXCEPTION`` before including any
asbind20 header and provide a definition of the function template. The
template parameter ``Exception`` is the exception type that would have been
thrown, and ``args...`` are the arguments which would have been passed to its
constructor.

.. code-block:: c++

    #define ASBIND20_NO_EXCEPTIONS 1
    #define ASBIND20_CUSTOM_ON_EXCEPTION 1

    #include <cstdio>
    #include <asbind20/asbind.hpp>

    namespace asbind20
    {
        template <typename Exception, typename... Args>
        void on_exception(Args&&... args)
        {
            // Report or handle the error here.
            // For example, inspect Exception and log the message.
            // Note that std::terminate() will still be called after this function returns.
            std::fputs("asbind20 error\n", stderr);
        }
    }

    // ... use asbind20 ...

The definition must be visible before any affected asbind20 API is
instantiated. Remember to define ``ASBIND20_NO_EXCEPTIONS`` manually if you
want to use this fallback in a build that has exception support enabled.
