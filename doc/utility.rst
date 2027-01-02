RAII Helpers
============

`RAII <https://en.cppreference.com/w/cpp/language/raii>`_ helpers for managing the lifetime of AngelScript objects.

The helpers which share the ownership of an entity — ``script_object``, ``script_context``,
``shared_script_engine``, ``script_typeinfo``, ``lockable_shared_bool`` and the script function
wrappers — are value types: copying one of them increases the reference count of the stored entity
and moving it transfers the ownership. They can be compared with each other, with a pointer and with
a reference of the stored entity, hashed by the address of the stored entity, and written to an
output stream, which prints that address. Therefore, they can be used as keys in
``std::unordered_map`` and ``std::unordered_set``.

Converting a helper to the underlying raw pointer is ``explicit``, so the helper never decays into a
pointer silently. Call ``get()`` when a raw pointer is needed, such as when calling a function which
is not part of asbind20:

.. code-block:: c++

    auto engine = asbind20::make_script_engine();

    asIScriptEngine* raw = engine.get();
    raw->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, true);

Passing a helper where a raw pointer is expected does not transfer the ownership. In the other
direction, the interfaces of asbind20 taking an engine accept the helpers directly, so
``global(engine)``, ``create_module(engine, "my_module")`` and friends work without an explicit
``get()``.

``script_engine`` is the unique owner of an engine, while ``request_context`` and
``reuse_active_context`` are non-copyable guards which return the context to the engine.

Script Engine
-------------

.. doxygenfunction:: asbind20::make_script_engine

.. doxygenclass:: asbind20::script_engine
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::make_shared_script_engine

.. doxygenclass:: asbind20::shared_script_engine
  :members:
  :undoc-members:

Script Context
--------------

.. doxygenfunction:: asbind20::current_context

.. doxygenclass:: asbind20::request_context
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::reuse_active_context
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::script_context
  :members:
  :undoc-members:

Script Object
-------------

.. doxygenclass:: asbind20::script_object
  :members:
  :undoc-members:

Script Type Information
-----------------------

.. doxygenclass:: asbind20::script_typeinfo
  :members:
  :undoc-members:


Lockable Shared Bool
--------------------

.. doxygenclass:: asbind20::lockable_shared_bool
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::make_lockable_shared_bool

Shared Object Interface
-----------------------

``shared_script_object_interface`` implements the reference counting shared by all the helpers above.
Deriving from it gives a helper the whole set of operations for free:

.. code-block:: c++

    class my_object
    {
    public:
        int AddRef() const;
        int Release() const;
    };

    class my_object_handle
        : public asbind20::shared_script_object_interface<my_object*>
    {
        using my_base = asbind20::shared_script_object_interface<my_object*>;

    public:
        using my_base::my_base;
    };

By default, the constructors and ``reset()`` increase the reference count of the passed entity.
The ``adopt_object`` tag tells the helper that the caller already owns a reference, so that the helper
takes that reference over instead of adding a new one:

.. code-block:: c++

    my_object_handle handle(obj);                          // Adds a reference
    my_object_handle adopted(asbind20::adopt_object, obj); // Takes over a reference owned by the caller

    handle.reset(obj);                                     // Adds a reference
    handle.reset(asbind20::adopt_object, obj);             // Takes over a reference owned by the caller
    handle.reset(*obj);                                    // Adds a reference, from a reference
    handle.reset(std::move(adopted));                      // Transfers the ownership from another helper

.. note::

    Adopting from another helper is rejected at compile time, because the source helper still owns its
    own reference, and adopting its entity without clearing it would result in two owners of one
    reference. Use ``reset(std::move(other))``, the copy constructor or the move constructor to transfer
    the ownership between helpers. For the same reason, ``reset(adopt_object, obj)`` does nothing if the
    stored entity is already ``obj``, i.e., the caller keeps the ownership of the passed reference.

.. doxygenstruct:: asbind20::adopt_object_t
  :members:
  :undoc-members:

.. doxygenvariable:: asbind20::adopt_object

.. doxygenclass:: asbind20::shared_script_object_interface
  :members:
  :undoc-members:

IO Helpers
==========

The bytecode helpers in this section are provided by ``<asbind20/io/stream.hpp>``,
which is included by ``<asbind20/asbind.hpp>``.
The script section loading helpers are provided by ``<asbind20/io/section.hpp>``,
which is not included by ``<asbind20/asbind.hpp>`` and must be included
explicitly.

.. doxygengroup:: ByteCode

.. doxygenstruct:: asbind20::io::load_byte_code_result
  :members:
  :undoc-members:

Loading Script Sections
-----------------------

.. doxygenfunction:: asbind20::io::load_string(module_pointer, cstring_ref, std::string_view, int)
.. doxygenfunction:: asbind20::io::load_file(module_pointer, const std::filesystem::path &, std::ios_base::openmode)

Script Enum Names
-----------------

``<asbind20/io/script_enum_io.hpp>`` provides ``asbind20::io::enum_names_map``
for looking up the names and numeric values of a registered script enum.

.. doxygenclass:: asbind20::io::enum_names_map
  :members:
  :undoc-members:

Example:

.. code-block:: c++

    #include <asbind20/io/script_enum_io.hpp>

    asITypeInfo* ti = /* type information of an enum */;
    asbind20::io::enum_names_map names(ti);

    auto key = static_cast<asbind20::script_enum_value_type>(my_enum::A);
    auto text = names.description(key);

    if(names.is_ambiguous(key))
    {
        // More than one name maps to the same value
    }

The map is a multimap: an enum value can have multiple names (aliases).
``find_first`` returns the first declared name, while ``is_ambiguous`` and
``count`` report whether multiple names exist for a value.
``copy_description_to`` writes the description to an output iterator.
When a value has no registered name, ``description`` falls back to
``TypeName(value)`` (or just the number if the type name is unavailable).
Iterating over the map yields ``(value, name)`` pairs.


Miscellaneous Utilities
=======================

.. doxygenfunction:: asbind20::to_string(asEContextState)
.. doxygenfunction:: asbind20::to_string(asERetCodes)

.. doxygenfunction:: asbind20::string_concat

Example:

.. code-block:: c++

    using asbind20::string_concat;

    // Concatenate any mix of string types
    const char* method = "my_method";
    std::string decl = string_concat("void f(", method, ')');
    assert(decl == "void f(my_method)");

    // Accepts std::string_view, cstring_ref, and characters
    std::string s = string_concat("hello", ' ', std::string_view("world"));
    assert(s == "hello world");

.. doxygenfunction:: asbind20::util::with_cstr

``with_cstr`` calls a callback with each argument converted to a null-terminated C string,
handling any string-like type including ``std::string``, ``std::string_view``,
``cstring_ref``, and ``util::fixed_string``:

.. code-block:: c++

    using asbind20::util::with_cstr;
    using namespace std::string_view_literals;

    std::string result = with_cstr(
        [](const char* a, const char* b, const char* c) {
            return std::string(a) + ' ' + b + ' ' + c;
        },
        "hello",
        "world"sv.substr(0, 3),  // "wor"
        asbind20::cstring_ref("!")
    );
    assert(result == "hello wor !");

.. doxygenclass:: asbind20::util::fixed_string
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::util::compressed_pair
  :members:
  :undoc-members:

Example:

.. code-block:: c++

    using asbind20::util::compressed_pair;

    compressed_pair<int, int> p{0, 1};
    assert(p.first() == 0);
    assert(p.second() == 1);

    p.first() = 2;
    p.second() = 3;

    // Structured binding support
    auto& [a, b] = p;
    assert(a == 2);
    assert(b == 3);

    // Swap
    compressed_pair<int, int> q{4, 5};
    p.swap(q);
    assert(p.first() == 4 && p.second() == 5);

Atomic Reference Counting
-------------------------

``atomic_counter`` wraps AngelScript's ``asAtomicInc`` / ``asAtomicDec`` for thread-safe reference counting.
It is designed for implementing the ``addref`` / ``release`` / ``get_refcount`` behaviours of a garbage-collected
``ref_class``.

Constructing an ``atomic_counter`` initializes the counter to 1. Prefix ``++`` and ``--`` call ``asAtomicInc``
and ``asAtomicDec`` respectively, returning the new value. The ``dec_and_try_destroy`` method decrements and,
if the counter reaches 0, invokes a destroyer callback — typically ``delete`` on the enclosing object.

Example: implementing reference counting for a garbage-collected script object:

.. code-block:: c++

    #include <asbind20/asbind.hpp>

    class my_gc_object
    {
    public:
        void addref()
        {
            m_flag = false;
            ++m_counter;
        }

        void release()
        {
            m_counter.dec_and_try_destroy(
                [](my_gc_object* self) { delete self; },
                this
            );
        }

        int get_refcount() const
        {
            return m_counter;
        }

        void set_gc_flag()  { m_flag = true; }
        bool get_gc_flag() const { return m_flag; }

        void enum_refs(asIScriptEngine*)  { /* enumerate references */ }
        void release_refs(asIScriptEngine*)  { /* release references */ }

    private:
        asbind20::atomic_counter m_counter;
        bool m_flag = false;
    };

    // Register as a GC reference type
    auto* engine = /* ... */;
    asbind20::ref_class<my_gc_object>(engine, "my_gc_object", asOBJ_GC)
        .addref(fp<&my_gc_object::addref>)
        .release(fp<&my_gc_object::release>)
        .get_refcount(fp<&my_gc_object::get_refcount>)
        .set_gc_flag(fp<&my_gc_object::set_gc_flag>)
        .get_gc_flag(fp<&my_gc_object::get_gc_flag>)
        .release_refs(fp<&my_gc_object::release_refs>)
        .enum_refs(fp<&my_gc_object::enum_refs>)
        .default_factory(use_policy<policies::notify_gc>);

See :ref:`the threading documentation <atomic-refcounting>` for the full API reference.

Range Views
-----------

asbind20 provides range views for iterating over AngelScript entities — type members, behaviours, enum values,
and even tokenized script source. When ``<ranges>`` is available (``__cpp_lib_ranges``), these views integrate with
standard range adaptors and algorithms.

All views expose ``begin()``/``end()``, ``size()``, and ``empty()``. Most iterators are random-access.

Type information views
~~~~~~~~~~~~~~~~~~~~~~

These views wrap an ``asITypeInfo*`` and enumerate its contents:

.. code-block:: c++

    #include <asbind20/ranges/ranges.hpp>

    const asITypeInfo* ti = /* ... */;

    // Iterate all methods (optionally exclude virtual methods)
    for(auto* func : asbind20::views::all_methods(ti)) {
        std::cout << func->GetName() << '\n';
    }

    // Iterate all behaviours (constructors, destructors, opAssign, etc.)
    for(auto [beh, func] : asbind20::views::all_behaviours(ti)) {
        std::cout << "behaviour " << beh << ": " << func->GetName() << '\n';
    }

    // Iterate all factories
    for(auto* func : asbind20::views::all_factories(ti)) {
        std::cout << func->GetName() << '\n';
    }

    // Iterate all enum values
    for(auto [name, value] : asbind20::views::all_enum_values(ti)) {
        std::cout << name << " = " << value << '\n';
    }

The ``all_enum_values`` factory defaults to ``int`` as the underlying type.
Use ``views::all_enum_values_of<std::uint64_t>(ti)`` for enums with a custom underlying type.

.. doxygenclass:: asbind20::ranges::all_methods_view
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::ranges::all_behaviours_view
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::ranges::all_factories_view
  :members:
  :undoc-members:

.. doxygenclass:: asbind20::ranges::all_enum_values_view
  :members:
  :undoc-members:

Tokenize view
~~~~~~~~~~~~~

``tokenize_view`` tokenizes a string of AngelScript source code lazily, yielding
``(asETokenClass, std::string_view)`` pairs:

.. code-block:: c++

    #include <asbind20/ranges/ranges.hpp>

    std::string_view code = "int foo = 42;";
    for(auto [tc, sv] : asbind20::ranges::tokenize_view(engine, code)) {
        if(tc == asTC_IDENTIFIER)
            std::cout << "identifier: " << sv << '\n';
    }

The view is an input range — it does not support random access or multi-pass iteration.

.. doxygenclass:: asbind20::ranges::tokenize_view
  :members:
  :undoc-members:

Script Reflection
=================

Helpers for inspecting the reflection information of script functions and modules. The returned
value is a ``asbind20::script_result``, so it can be inspected in the same way as any other script
invocation result: it is convertible to ``bool``, and on failure it carries the error code reported
by AngelScript. The string fields in the returned structures are non-owning references into the
script data, which stay valid as long as the function or module exists.

Every helper is available in two flavors — taking a reference, or taking a pointer which may be
``nullptr``. Passing a null pointer yields ``asINVALID_ARG`` instead of crashing.

.. code-block:: c++

    #include <asbind20/asbind.hpp>
    #include <asbind20/util/script_refl.hpp>

    auto* f = m->GetFunctionByName("f");

    auto param = asbind20::get_func_param_info(f, 0);
    if(param)
    {
        std::cout << "parameter 0: " << param->name
                  << ", type id: " << param->type_id << '\n';
    }
    else
    {
        std::cout << "failed with error code " << param.error() << '\n';
    }

Function Parameters
-------------------

.. doxygenstruct:: asbind20::script_func_param_info
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::get_func_param_info(const_function_reference, arg_index_type)
.. doxygenfunction:: asbind20::get_func_param_info(const_function_pointer, arg_index_type)

Function Variables
------------------

The parameters of the function are stored in the variable list as well, so the local variables
start after them. The returned information requires the function to have script data attached,
otherwise an error is reported.

.. doxygenstruct:: asbind20::script_func_var_info
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::get_func_var_info(const_function_reference, arg_index_type)
.. doxygenfunction:: asbind20::get_func_var_info(const_function_pointer, arg_index_type)

Global Variables
----------------

.. doxygenstruct:: asbind20::script_global_var_info
  :members:
  :undoc-members:

.. doxygenfunction:: asbind20::get_global_var_info(const_module_reference, arg_index_type)
.. doxygenfunction:: asbind20::get_global_var_info(const_module_pointer, arg_index_type)

Debugging
=========

Debugging helpers (source locations, GC statistics, string extraction,
bytecode dumping, stack traces and formatted logging) are documented in
:doc:`debugging`.
