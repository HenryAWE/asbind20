Prerequisites
=============

- AngelScript 2.37.0 or newer.
- Any C++ compiler that supports C++20 features required by this library.
  This library mainly depends on ``requires`` and ``<concepts>`` from C++20.
- (Optional) `{fmt} <https://fmt.dev/>`_ if you want to use it instead of the
  standard library ``<format>`` as the formatting backend.
  See :doc:`formatting` for details.

If the compiler and standard library support newer features like C++23,
asbind20 will enable support for them.

Compile-time configuration macros and custom exception handling are described
in :doc:`configuration`.

There is a nightly build script in asbind20's CI,
testing its compatibility with `the latest WIP version of AngelScript <https://www.angelcode.com/angelscript/wip.php>`_.
If you are using a WIP version of AS for the newest features or fixes,
you need to consider using the latest release of asbind20,
or even the development branch.

Supported Platforms
===================

Currently, the following platforms and compilers are officially supported and `tested by CI <https://github.com/HenryAWE/asbind20/blob/master/.github/workflows/build.yml>`_.
However, asbind20 on other platforms, architectures or compiler toolchains supported by AngelScript should work as expected too.

.. list-table::
  :widths: auto
  :header-rows: 1

  * - Platform
    - Architecture
    - Compiler
  * - Windows
    - x86, x64
    - MSVC latest
  * - Windows
    - x64
    - Clang-Cl latest
  * - Linux (Ubuntu)
    - x64
    - GCC 12, 13, 14 |br|
      Clang 15, 18, 19
  * - Linux (Ubuntu)
    - arm64
    - Clang 18
  * - macOS
    - arm64
    - Xcode latest-stable
  * - Emscripten
    - wasm
    - emsdk 4.0.18

- The "latest" or "latest-stable" in the above table mean the (stable) latest version of the compiler toolchain available in CI when asbind20 releases a new stable version.
  You can check the release date of historical versions in the :doc:`changelog`.

- Newer Clang toolchains (like Clang 18+) support both libstdc++ and libc++,
  while the older toolchains (like Clang 15) on libstdc++ are not guaranteed to work as expected.

- Additionally, the Clang 18 toolchain on x64 Linux is tested for compiling with address sanitizer and ``AS_USE_NAMESPACE`` enabled.

.. note::
  This library on older compiler toolchains, like GCC 12, still works as expected in most situations,
  but it might need some workarounds to deal with defects of the compiler, e.g., additional ``typename`` in template-related code.
  Please use newer compiler toolchains if possible.

Integrate into Your Project
===========================

Please first follow the `tutorial of AngelScript to build and install it <https://www.angelcode.com/angelscript/sdk/docs/manual/doc_compile_lib.html>`_,
or use a package manager like `vcpkg <https://github.com/microsoft/vcpkg>`_.

Besides, if your project has a custom location of ``<angelscript.h>``, you can include it before any asbind20 headers.
This library detects the ``ANGELSCRIPT_H`` macro to avoid including the AngelScript library a second time.

1. Copy into Your Project
-------------------------

This is a header-only library.
You can directly copy all the files under ``include/`` into your project,
then set a correct include directory for your project.

2. Integration Using CMake
--------------------------

CMake 3.20 or newer is required.

A. Submodule
~~~~~~~~~~~~

You can add asbind20 through git submodule and then use ``add_subdirectory``.

.. code-block:: cmake

    add_subdirectory("directory/of/asbind20")

    target_link_libraries(main PRIVATE asbind20::asbind20)

B. FetchContent
~~~~~~~~~~~~~~~

Use CMake's ``FetchContent`` to download asbind20 at configure time:

.. code-block:: cmake

    include(FetchContent)

    FetchContent_Declare(
        asbind20
        GIT_REPOSITORY https://github.com/HenryAWE/asbind20.git
        GIT_TAG v2.0.0       # replace with the version you need
    )

    # AngelScript must be available before asbind20
    find_package(Angelscript REQUIRED)

    FetchContent_MakeAvailable(asbind20)

    target_link_libraries(main PRIVATE asbind20::asbind20)

.. note::
    asbind20 requires AngelScript to be findable via ``find_package(Angelscript)``.
    If AngelScript is also fetched via ``FetchContent``, make sure it is made available
    before asbind20.

C. Build and Install
~~~~~~~~~~~~~~~~~~~~

Alternatively, you can install and link against asbind20 using CMake.

.. code-block:: sh

    cmake -S . -B build
    cmake --install build

Then, link the library in a ``CMakeLists.txt``.

.. code-block:: cmake

    find_package(asbind20 REQUIRED)

    target_link_libraries(main PRIVATE asbind20::asbind20)

3. Integration with XMake Projects
----------------------------------

Since version 1.6.0, asbind20 has been accepted into the `official package registry (xmake-repo) <https://github.com/xmake-io/xmake-repo>`_.
You can easily add asbind20 as a dependency of your project.

.. code-block:: lua

    add_requires("asbind20")

    target("main")
        -- ... --
        add_packages("asbind20")

Please check the `official documentation of XMake about adding packages <https://xmake.io/guide/project-configuration/add-packages.html>`_ for more details.
