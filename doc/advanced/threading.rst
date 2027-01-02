Multithreading
==============

There are some utilities for using AngelScript in a multithreading environment.

.. note::
  AngelScript does not support multithreading on all platforms.

  .. doxygenfunction:: asbind20::has_threads

Initializing and Cleaning the Multithreading Environment
--------------------------------------------------------

`According to the official document <https://www.angelcode.com/angelscript/sdk/docs/manual/doc_adv_multithread.html#doc_adv_multithread_1>`_,
AngelScript needs some additional effort to work in a multithreading environment.

The following functions are provided by the external header ``concurrent/threading.hpp``.

.. doxygenfunction:: asbind20::concurrent::auto_thread_cleanup
.. doxygenfunction:: asbind20::concurrent::prepare_multithread

Example code:

.. code-block:: c++

    #include <thread>
    #include <asbind20/asbind.hpp>
    #include <asbind20/concurrent/threading.hpp>

    int main()
    {
        if(!asbind20::has_threads())
        {
            std::cerr << "AS_NO_THREADS" << std::endl;
            return 1;
        }

        using namespace asbind20;
        concurrent::prepare_multithread();

        auto engine = make_script_engine();

        auto* m = create_module(engine, "script_multithreading");
        m->AddScriptSection(
            "script_multithreading",
            "int fn(int arg) { return arg * 2; }"
        );
        m->Build();
        auto* f = m->GetFunctionByName("fn");

        std::condition_variable cv;
        std::mutex mx;
        int result = -1;

        auto helper = [&, f](int arg)
        {
            concurrent::auto_thread_cleanup();

            {
                using namespace std::chrono_literals;

                request_context ctx(engine);
                std::this_thread::sleep_for(3ms); // Emulates running a complex script
                auto r = script_invoke<int>(ctx, f, arg);
                std::unique_lock lock(mx);
                result = r.value();
            }

            cv.notify_all();
        };

        std::thread thr(helper, 10);
        thr.detach();
        {
            std::unique_lock lock(mx);
            cv.wait(lock);
        }
        assert(result == 20);

        return 0;
    }

Thread Cleanup Guard
~~~~~~~~~~~~~~~~~~~~

``auto_thread_cleanup`` keeps a thread-local ``thread_cleaner`` object which
calls ``asThreadCleanup()`` when the thread ends. You can also create a
``thread_cleaner`` explicitly to clean up at the end of a smaller scope:

.. doxygenstruct:: asbind20::concurrent::thread_cleaner
  :members:
  :undoc-members:

Asynchronous Invocation
~~~~~~~~~~~~~~~~~~~~~~~

``concurrent::async`` wraps ``std::async`` and automatically calls
``auto_thread_cleanup()`` in the thread which executes the function:

- ``async(std::launch policy, f, args...)`` uses the given launch policy.
- ``async(f, args...)`` uses
  ``std::launch::async | std::launch::deferred``, letting the implementation
  choose whether to run the function on a new thread or deferred. Pass
  ``std::launch::async`` explicitly if a new thread is required.

.. code-block:: c++

    #include <asbind20/asbind.hpp>
    #include <asbind20/concurrent/threading.hpp>

    auto future = asbind20::concurrent::async(
        std::launch::async,
        [&engine, f]()
        {
            asbind20::request_context ctx(engine);
            return asbind20::script_invoke<int>(ctx, f, 21).value();
        }
    );
    int result = future.get();

Make sure ``concurrent::prepare_multithread()`` has been called before creating
any script engine, as shown in the example above.

Locks
-----

The weak reference flag (``asILockableSharedBool*``) is lockable.

The ``lockable_shared_bool`` class (documented in :doc:`../utility`) wraps the weak reference flag for use with ``std::lock_guard``.

.. warning::

    ``lockable_shared_bool::set_flag()`` deadlocks if the calling thread already holds the lock,
    because the underlying ``asILockableSharedBool::Set()`` acquires the lock itself. Call
    ``set_flag()`` outside of the ``std::lock_guard`` scope, and use the lock only for grouping
    reads which must be consistent with each other.

The AngelScript library provides global exclusive and shared locks.
The wrappers for them are provided by the header ``<asbind20/concurrent/mutex.hpp>``.

.. doxygenvariable:: asbind20::script_lock
.. doxygenclass:: asbind20::script_lock_t
    :members: lock, unlock, lock_shared, unlock_shared

Example code:

.. code-block:: c++

    {
        std::unique_lock lk(asbind20::script_lock);
        // Writing
    }

.. code-block:: c++

    {
        std::shared_lock lk(asbind20::script_lock);
        // Reading
    }

Atomic Reference Counting
-------------------------

.. _atomic-refcounting:

.. doxygenclass:: asbind20::atomic_counter
  :members:
  :undoc-members:

For garbage collected types,
`please read the official document about thread safety and GC <https://www.angelcode.com/angelscript/sdk/docs/manual/doc_gc_object.html#doc_reg_gcref_4>`_.
