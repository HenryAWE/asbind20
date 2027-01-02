include(GoogleTest)

option(asbind_dev_warning_as_error "Treat warnings as errors in development builds" ON)
mark_as_advanced(asbind_dev_warning_as_error)

aux_source_directory(src shared_test_lib_src)
# Keep this an OBJECT library: the sanitizer report hooks in
# src/sanitizer_integration.cpp are only referenced by the sanitizer runtime
# and would not be extracted from a static archive, so their object files
# must be linked unconditionally.
add_library(shared_test_lib OBJECT ${shared_test_lib_src})
target_compile_definitions(shared_test_lib PUBLIC ASBIND20_CUSTOM_ON_EXCEPTION=1)
target_link_libraries(shared_test_lib PUBLIC asbind20 GTest::gtest GTest::gmock GTest::gtest_main)
# Enable warnings for development
if(${asbind_dev_warning_as_error})
    target_compile_options(shared_test_lib PUBLIC
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /WX>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Werror -Wold-style-cast>
        # Workaround for GCC and GoogleTest, see https://github.com/google/googletest/issues/4232
        $<$<CXX_COMPILER_ID:GNU>:-Wno-error=restrict -Wno-restrict>
    )
endif()
target_include_directories(shared_test_lib PUBLIC "include")

add_subdirectory("test")
