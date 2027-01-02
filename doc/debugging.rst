.. _debugging:

Debugging Tools
===============

asbind20 provides helpers for inspecting scripts, their execution state and
bytecode, and for writing formatted messages to the AngelScript message
callback.

The following helpers are available from ``<asbind20/debugging.hpp>``, which is
also included by ``<asbind20/asbind.hpp>``:

- ``get_function_section_name``
- ``script_source_location``
- ``gc_statistics`` and ``get_gc_statistics``
- ``extract_string`` and ``extract_string_result``

The bytecode dumper, stack trace helpers and logging helpers are provided by
separate headers and need to be included explicitly:

- ``<asbind20/debugging/dump_bytecode.hpp>``
- ``<asbind20/debugging/stacktrace.hpp>``
- ``<asbind20/debugging/logging.hpp>``

Function Section Name
---------------------

``get_function_section_name`` returns the name of the script section in which
a function is declared. It provides both reference and pointer overloads;
passing a null function pointer returns an empty ``cstring_ref``.

.. doxygenfunction:: asbind20::debugging::get_function_section_name(const_function_pointer)

Script Source Location
----------------------

``script_source_location`` stores the section name, function name, line and
column of a location in a script. The section name and function name are
non-owning ``cstring_ref`` values referring to script data, so copy them if
they need to outlive the script function or module.

.. doxygenclass:: asbind20::debugging::script_source_location
  :members:
  :undoc-members:

Locations can be created from a script context or from a function:

.. code-block:: c++

    #include <asbind20/asbind.hpp>

    asbind20::request_context ctx(engine);

    // Location of the function on the top of the call stack
    auto loc = asbind20::debugging::script_source_location::from_context(ctx);

    // Location at the given stack level
    auto upper = asbind20::debugging::script_source_location::from_context(ctx, 1);

    // Location where a script function is declared
    auto decl_loc = asbind20::debugging::script_source_location::from_function(f);

    std::cout << loc.description() << '\n';

The ``from_context`` overloads accept a context pointer as well; passing a null
pointer produces an empty location. ``from_current_context`` uses the currently
active context (see ``current_context`` in :doc:`utility`). The
``from_function`` overloads require AngelScript 2.38 or newer
(``ASBIND20_HAS_SCRIPT_FUNCTION_GET_DECLARED_AT``).

GC Statistics
-------------

.. doxygenstruct:: asbind20::debugging::gc_statistics
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::debugging::get_gc_statistics(const_engine_pointer)

``get_gc_statistics`` also accepts an engine reference or a RAII engine helper.
The result can be destructured or indexed, and ``description()`` returns a
human-readable summary:

.. code-block:: c++

    auto stats = asbind20::debugging::get_gc_statistics(engine);
    auto [current_size, destroyed, detected, new_objects, new_destroyed] = stats;
    std::cout << stats.description() << '\n';

String Extraction
-----------------

Tools for extracting a string from script without knowing its underlying type.

The result is an alias of ``asbind20::script_result<std::string>``, so the
returned value can be inspected in the same way as any other script invocation
result.

.. doxygentypedef:: asbind20::debugging::extract_string_result

.. doxygenfunction:: asbind20::debugging::extract_string(const_string_factory_pointer, const void*)

The helpers also have overloads taking a ``const asIStringFactory&`` and, when
AngelScript 2.38 or newer is used (``ASBIND20_HAS_GET_STRING_FACTORY``), an
engine reference, null-able engine pointer, or RAII engine helper:

.. code-block:: c++

    auto result = asbind20::debugging::extract_string(engine, ptr_to_script_string);
    if(result)
        std::cout << result.value() << '\n';

Bytecode Dumping
----------------

The header ``<asbind20/debugging/dump_bytecode.hpp>`` provides tools to
disassemble the bytecode of a script function into a human-readable form:

- ``bytecode_span`` is an alias of ``std::span<const asDWORD>``.
- ``get_bytecode`` returns the bytecode span of a function. The pointer
  overload returns an empty span for a null function.
- ``dump_bytecode`` writes the disassembly to an output iterator and returns
  the advanced iterator.
- ``print_bytecode`` writes the disassembly to a ``std::ostream`` and returns
  the stream. It provides overloads taking a ``bytecode_span``, a function
  reference or a function pointer.

.. code-block:: c++

    #include <asbind20/debugging/dump_bytecode.hpp>

    // Print the disassembly of a script function
    asbind20::debugging::print_bytecode(std::cout, func);

    // Dump to an output iterator
    std::string out;
    auto bcs = asbind20::debugging::get_bytecode(func);
    asbind20::debugging::dump_bytecode(std::back_inserter(out), bcs);

Stack Traces
------------

The header ``<asbind20/debugging/stacktrace.hpp>`` provides tools to capture
the call stack of a script context.

``stacktrace_entry`` represents one frame of the call stack. It can be created
from a context and a stack level, and provides ``get_function()``,
``description()``, boolean conversion and stream output.

``basic_stacktrace<Allocator>`` stores a sequence of ``stacktrace_entry``
objects, and ``stacktrace`` is an alias of
``basic_stacktrace<std::allocator<stacktrace_entry>>``. A stack trace can be
created with:

- ``basic_stacktrace::from_context(ctx)``: capture all frames of the given
  context (a null context pointer produces an empty trace).
- ``basic_stacktrace::current()``: capture the frames of the currently active
  context.

A stack trace provides ``size()``, ``empty()``, ``begin()``/``end()``,
``description()`` and stream output. ``to_string`` is also provided for both
``stacktrace_entry`` and ``basic_stacktrace``.

.. code-block:: c++

    #include <asbind20/debugging/stacktrace.hpp>

    asbind20::request_context ctx(engine);
    auto trace = asbind20::debugging::stacktrace::from_context(ctx);
    std::cout << trace.description();

Formatting support for stack traces is described in :doc:`formatting`.

Formatted Logging
-----------------

The header ``<asbind20/debugging/logging.hpp>`` provides helpers which format
a message with the selected formatting backend and write it through the
message callback of the engine. These helpers are available only when a
formatting backend is selected (``ASBIND20_HAS_FORMAT_LIBRARY`` is defined);
see :doc:`formatting` for how to select a backend.

The helpers are in the inline namespace ``asbind20::debugging::logging``, so
``asbind20::debugging::logging::info`` and ``asbind20::debugging::info`` refer
to the same function. ``log_level_type`` is an alias of ``asEMsgType``.

Available functions:

- ``vlog(type, engine, loc, fmt, format_args)``: takes
  ``asbind20::io::fmtlib::format_args`` as produced by
  ``asbind20::io::fmtlib::make_format_args``.
- ``log(type, engine, loc, fmt, args...)``: formats ``args...`` according to
  ``asEMsgType`` and writes the message.
- ``info(engine, loc, fmt, args...)``, ``warn(engine, loc, fmt, args...)`` and
  ``error(engine, loc, fmt, args...)``: same as ``log`` with the corresponding
  message type.

The ``engine`` parameter accepts an engine reference, an engine pointer, or
an RAII engine helper. A null engine pointer returns ``asINVALID_ARG``. The
return value is the result of ``asIScriptEngine::WriteMessage()``.

.. code-block:: c++

    #include <asbind20/debugging/logging.hpp>

    asbind20::request_context ctx(engine);
    auto location = asbind20::debugging::script_source_location::from_context(ctx, 0);

    asbind20::debugging::logging::info(
        engine, location, "Loaded {} modules", module_count
    );
    asbind20::debugging::logging::warn(
        engine, location, "Unexpected value: {}", value
    );
