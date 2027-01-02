Invoking Script Interfaces
==========================

Invoking a Script Function
--------------------------

This library can automatically convert arguments in C++ for invoking an AngelScript function.

.. doxygenfunction:: asbind20::script_invoke(context_reference, function_pointer, Args&&...)

This example assumes the ``std::string`` is registered as script string type.
You can replace ``std::string`` with your own underlying string type.

AngelScript function:

.. code-block:: AngelScript

    string test(int a, int&out b)
    {
        b = a + 1;
        return "test";
    }

C++ code:

.. code-block:: c++

    asIScriptEngine* engine = /* Get a script engine */;
    asIScriptModule* m = /* Build the above script */;
    asIScriptFunction* func = m->GetFunctionByName("test");
    if(!func)
        /* Error handling */

    // Manage script context using the RAII helper
    asbind20::request_context ctx(engine);

    int val = 0;
    auto result = asbind20::script_invoke<std::string>(
        ctx, func, 1, std::ref(val) // The reference needs a wrapper
    );

    assert(result.value() == "test");
    assert(val == 2);

Using a Script Class
--------------------

The library provides tools for instantiating a script class.

.. doxygenfunction:: asbind20::instantiate_class(context_pointer, const_typeinfo_pointer)

The ``script_invoke`` also supports invoking a method, a.k.a., member function.
You need to place the script object before the script function pointer in the argument list.
This is designed to simulate a method call ``obj.method()``.

The type of script object can be either ``(const) void*`` or a type that can be cast into ``(const) asIScriptObject*``.

.. doxygenfunction:: asbind20::script_invoke(context_reference, Object&&, function_pointer, Args&&...)

The script class defined in AngelScript:

.. code-block:: AngelScript

    class my_class
    {
        int m_val;

        void set_val(int new_val) { m_val = new_val; }
        int get_val() const { return m_val; }
        int& get_val_ref() { return m_val; }
    };

C++ code:

.. code-block:: c++

    asIScriptEngine* engine = /* Get a script engine */;
    asIScriptModule* m = /* Build the above script */;
    asITypeInfo* my_class_t = m->GetTypeInfoByName("my_class");

    asbind20::request_context ctx(engine);

    auto my_class = asbind20::instantiate_class(ctx, my_class_t);

    asIScriptFunction* set_val = my_class_t->GetMethodByDecl("void set_val(int)");
    asbind20::script_invoke<void>(ctx, my_class, set_val, 3);

    asIScriptFunction* get_val = my_class_t->GetMethodByDecl("int get_val() const");
    auto val = asbind20::script_invoke<int>(ctx, my_class, get_val);

    assert(val.value() == 3);

    asIScriptFunction* get_val_ref = my_class_t->GetMethodByDecl("int& get_val_ref()");
    auto val_ref = asbind20::script_invoke<int&>(ctx, my_class, get_val_ref);

    assert(val_ref.value() == 3);

    *val_ref = 7;

    val = asbind20::script_invoke<int>(ctx, my_class, get_val);
    assert(val.value() == 7);

Script Function Objects
-----------------------

``script_function`` and ``script_method`` wrap an ``asIScriptFunction*`` with ownership semantics,
tracking the module reference count to keep the function valid even after the module is discarded.
``script_function_ref`` and ``script_method_ref`` are non-owning counterparts.
``get()`` returns the wrapped ``asIScriptFunction*``, and the owning wrappers can be copied, moved,
compared and hashed by that pointer.

.. code-block:: c++

    #include <asbind20/asbind.hpp>

    auto engine = asbind20::make_script_engine();
    auto* m = asbind20::create_module(engine, "test");
    m->AddScriptSection("test", "int test() { return 42; }");
    m->Build();

    // Owning wrapper — keeps the function alive after the module is discarded.
    // `GetFunctionByName()` returns a borrowed pointer, so the constructor
    // adds a reference here.
    asbind20::script_function<int()> f(m->GetFunctionByName("test"));

    // Take over a reference which is already owned, without increasing the
    // reference count. It is meant for the APIs returning a new reference,
    // such as `asIScriptModule::CompileFunction()`.
    asIScriptFunction* raw = nullptr;
    m->CompileFunction("sec", "int compiled() { return 1; }", 0, 0, &raw);
    asbind20::script_function<int()> owned(asbind20::adopt_object, raw);

    m->Discard(); // module is discarded, but f still holds a reference

    asbind20::request_context ctx(engine);
    auto result = f(ctx);
    assert(result.value() == 42);

    // Non-owning lightweight reference
    asbind20::script_function_ref<int()> rf = f;
    assert(rf.get() == f.get());

    // Convert ref back to owning
    asbind20::script_function<int()> another = rf;
    assert(another.get() == rf.get());

    // Reset releases ownership
    f.reset();
    assert(!f);
    assert(f.get() == nullptr);

.. note::

    The previous name of ``get()``, ``target()``, is kept as a deprecated alias.
    ``script_function_ref`` and ``script_method_ref`` do not own the function and
    therefore have no hash specialization; hash the owning wrapper or ``get()``
    instead.

``script_method`` works the same way for member functions. Define a script class
and wrap its methods:

.. code-block:: c++

    auto* m2 = asbind20::create_module(engine, "test2");
    m2->AddScriptSection("test2",
        "class foo { int get_val() const { return 42; } };");
    m2->Build();

    auto* ti = m2->GetTypeInfoByName("foo");
    auto foo_t = asbind20::script_typeinfo(ti);

    asbind20::request_context ctx(engine);
    auto foo = asbind20::instantiate_class(ctx, foo_t);

    asbind20::script_method<int()> get_val(ti->GetMethodByName("get_val"));
    auto val = get_val(ctx, foo);
    assert(val.value() == 42);

    // Non-owning ref
    asbind20::script_method_ref<int()> rf = get_val;
    auto val2 = rf(ctx, foo);
    assert(val2.value() == 42);

Invocation Tools Reference
---------------------------

.. doxygenfunction:: asbind20::get_context_result(context_reference)

The result types of script invocation consist of the primary template,
specialization for references, and specialization for ``void``.

.. doxygenclass:: asbind20::script_invoke_result
  :members:
  :undoc-members:

The library also provides specializations for reference types (``script_invoke_result<T&>``) and ``void`` (``script_invoke_result<void>``).

Setting Arguments Manually
~~~~~~~~~~~~~~~~~~~~~~~~~~

``script_invoke`` uses the following helpers internally. They can also be used
directly when a script context is prepared and executed in separate steps.

.. code-block:: c++

    asbind20::request_context ctx(engine);
    ctx->Prepare(func);

    asbind20::set_script_arg(ctx, 0, 42);

    int val = 0;
    // The reference wrapper is required for passing the argument by reference
    asbind20::set_script_arg(ctx, 1, std::ref(val));

    ctx->Execute();

- ``set_script_arg(ctx, idx, value)`` sets argument ``idx`` of the prepared
  context. It supports integral and floating-point values, enumerations,
  ``std::reference_wrapper<T>`` (passing the referenced value by address),
  pointers, object handles, and class types. Customization points in
  ``asbind20::type_traits<T>`` are honored when they are defined. It returns
  the AngelScript result code.
- ``set_script_object(ctx, obj)`` sets the object (``this`` pointer) for a
  method invocation. ``obj`` can be a ``const void*`` or any
  ``script_object_handle`` such as ``asIScriptObject*`` or ``script_object``.
- ``apply_script_args(ctx, tuple)`` calls ``set_script_arg`` for each element
  of ``tuple``, using sequential argument indices starting from 0. The return
  codes of the individual calls are ignored. The context must be prepared
  before calling this function.

Both ``context_reference`` and ``context_pointer`` overloads are provided for
these helpers. The pointer overloads assert that the context pointer is not
null.

.. code-block:: c++

    asbind20::apply_script_args(
        ctx, std::forward_as_tuple(42, std::ref(val))
    );

Compiling Script Functions at Runtime
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

``compile_function`` compiles a piece of script source code into a function
directly, without adding a section to a module. The result is wrapped in
``compile_function_result``, which owns the compiled function.

``compile_function<Signature>(module, section_name, code, line_offset = 0, add_to_module = false)``
accepts a module reference or a null-able module pointer. Passing a null module
pointer produces a result with ``asINVALID_ARG``. If ``add_to_module`` is
``true``, the compiled function is added to the module and can be retrieved by
name as well.

.. code-block:: c++

    #include <asbind20/asbind.hpp>

    auto compiled = asbind20::compile_function<int(int)>(
        m,
        "runtime_helper",
        "int add_one(int a) { return a + 1; }"
    );

    if(compiled)
    {
        asbind20::request_context ctx(engine);
        auto result = compiled.get()(ctx, 41);
        assert(result.value() == 42);
    }
    else
    {
        std::cerr << "compilation failed: " << compiled.result() << '\n';
    }

``compile_function_result<Signature>`` is move-only and provides:

- ``get()``: returns the owning ``script_function<Signature>``. The ``const&``
  overload returns a copy sharing the ownership, while the ``&&`` overload
  moves it out.
- ``result()``: returns the raw result code of
  ``asIScriptModule::CompileFunction()`` (a negative value on error).
- ``error()``: returns the result as ``asERetCodes`` (``asSUCCESS`` on
  success).
- ``operator bool()``: ``true`` if the compilation succeeded.

Generic Calling Convention Helpers
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

``<asbind20/generic.hpp>`` (included by ``<asbind20/asbind.hpp>``) provides
helpers for manually writing functions using the generic calling convention:

- ``get_generic_arg<T>(gen, idx)`` retrieves argument ``idx`` as ``T``. It
  supports integrals, floating-point values, enums, references, classes,
  ``asIScriptObject*``, ``asITypeInfo*``, ``asIScriptEngine*``, and other
  pointers. Customization points in ``asbind20::type_traits<T>`` are honored.
- ``set_generic_return<Return>(gen, value)`` sets the return value to
  ``value``. It supports reference, pointer, class, enum, integral and
  floating-point return types, and honors ``type_traits<Return>``. For
  non-movable class types, ``set_generic_return_by`` can construct the return
  value directly into the script return location.
- ``set_generic_return_by<Return>(gen, fn, args...)`` invokes ``fn`` with
  ``args...`` and stores its result as the script return value. For ``void``,
  it just invokes ``fn``.
- ``get_generic_object<T>(gen)`` returns the object pointer (if ``T`` is a
  pointer type) or a reference to the object (otherwise).
- ``get_generic_auxiliary<T>(gen)`` is the same as ``get_generic_object`` but
  uses the auxiliary pointer.
- ``get_generic_typeinfo(gen, idx = 0)`` returns the hidden type information
  argument of a template class.
- ``get_generic_this<FunctionType, CallConv>(gen)`` returns the ``this``
  pointer or reference according to the calling convention of the wrapped
  function. For ``asCALL_THISCALL_ASGLOBAL`` the object is read from the
  auxiliary pointer; for ``asCALL_THISCALL_OBJFIRST`` and
  ``asCALL_THISCALL_OBJLAST``, use ``get_generic_auxiliary`` to access the
  auxiliary pointer.

All of these functions have both ``generic_reference`` and
``generic_pointer`` (null-able) overloads. The pointer overloads assert that
the pointer is not null.

.. code-block:: c++

    void add_one(asIScriptGeneric* gen)
    {
        int a = asbind20::get_generic_arg<int>(gen, 0);
        asbind20::set_generic_return<int>(gen, a + 1);
    }

Retrieving Return Values from a Context
~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

``get_script_return<T>(ctx)`` reads the return value of type ``T`` from a
context whose execution has finished (the state must be
``asEXECUTION_FINISHED``). It supports references, pointers, script objects,
class types, enums, integral and floating-point types, and honors
``asbind20::type_traits<T>``. ``script_invoke_result`` uses this function
internally.

.. code-block:: c++

    ctx->Execute();
    int result = asbind20::get_script_return<int>(ctx);

Both ``context_reference`` and ``context_pointer`` overloads are provided; the
pointer overload asserts that the pointer is not null.
