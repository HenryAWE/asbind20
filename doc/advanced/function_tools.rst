.. _function-tools:

Function Wrappers
=================

The helpers described in this page are provided by the header
``<asbind20/bind/function_tools.hpp>`` (which is also included by
``<asbind20/asbind.hpp>``) in the namespace ``asbind20::fn_tools``.

They generate compile-time wrappers for C++ functions whose signature does not
match the script declaration exactly. Unlike :doc:`generic wrappers <generic>`,
these wrappers keep the parameters of the original function; they only adapt its
return value or how a constructor creates the object.

.. doxygenfunction:: asbind20::fn_tools::as_ctor_fn
.. doxygenfunction:: asbind20::fn_tools::map_ret
.. doxygenconcept:: asbind20::fn_tools::wrapped_function

.. _fn-tools-map-ret:

Converting or Discarding the Return Value
-----------------------------------------

``map_ret<Return>`` wraps a free function or member function so that its return
value is converted to ``Return``. If ``Return`` is ``void``, the return value is
discarded, and any temporary is destroyed normally.

This is useful when the return type of the C++ function differs from the script
declaration, e.g., returning ``std::size_t`` from a function declared as
``uint``, or when the script declaration ignores a result.

The wrapper is accepted by ``global::function`` (for free functions) and
``method`` (for member functions), for both native and generic calling
conventions. Use ``fp<>`` to pass the function pointer, and ``use_generic`` (or
a ``ForceGeneric`` generator such as ``global<true>``) when the generic wrapper
is needed.

.. code-block:: c++

    #include <asbind20/asbind.hpp>

    std::size_t return_sz(int a, int b);
    std::string make_string(int val);

    struct helper
    {
        std::size_t get_size(int a) const;
    };

    asbind20::global(engine)
        .function(
            "uint return_ui(int a, int b)",
            asbind20::fn_tools::map_ret<asUINT>(asbind20::fp<&return_sz>)
        )
        // The return value of make_string() is discarded
        .function(
            "void discard(int val)",
            asbind20::fn_tools::map_ret<void>(asbind20::fp<&make_string>)
        );

    asbind20::value_class<helper>(engine, "helper")
        .method(
            "uint get_size(int a) const",
            asbind20::fn_tools::map_ret<asUINT>(asbind20::fp<&helper::get_size>)
        );

The wrapped function can also be given directly as a non-type template
argument:

.. code-block:: c++

    asbind20::fn_tools::map_ret<asUINT, &return_sz>()

Note that non-static member functions wrapped with ``map_ret`` use
``asCALL_CDECL_OBJFIRST`` for the native calling convention, which matches how
``method`` registers wrapped member functions. Static member functions and free
functions are registered as ordinary functions.

.. _fn-tools-as-ctor-fn:

Creating a Constructor from a Factory Function
----------------------------------------------

``as_ctor_fn<&Fn>()`` wraps a function returning an instance of the class so that
it can be used as a constructor function. The wrapper constructs the object in
the memory provided by AngelScript, using the value returned by ``Fn``:

.. code-block:: c++

    new(mem) Class(std::invoke(Fn, args...));

The parameters of ``Fn`` become the parameters of the constructor. This is
useful when the class is normally created by a factory function instead of a
constructor taking the same parameters.

.. code-block:: c++

    struct my_class
    {
        my_class() = default;

        // Created by a factory function in the application
        static my_class from_parts(int a, float b);
    };

    asbind20::value_class<my_class>(engine, "my_class")
        .constructor_function(
            "int a, float b",
            asbind20::fn_tools::as_ctor_fn<&my_class::from_parts>()
        );

It is accepted by ``value_class::constructor_function``, including the
overloads taking ``use_explicit`` and the ``use_generic`` overloads:

.. code-block:: c++

    // ...
        .constructor_function(
            "int a, float b",
            asbind20::use_explicit,
            asbind20::fn_tools::as_ctor_fn<&my_class::from_parts>()
        )
        .constructor_function(
            asbind20::use_generic,
            "int a, float b",
            asbind20::fn_tools::as_ctor_fn<&my_class::from_parts>()
        );

.. note::
    ``as_ctor_fn`` is intended for value classes registered with
    ``value_class``. It does not pass the hidden ``asITypeInfo*`` argument used
    by template classes.
