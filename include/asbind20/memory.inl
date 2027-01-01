#ifndef ASBIND20_MEMORY_INL
#define ASBIND20_MEMORY_INL

#pragma once

#include "memory.hpp"
#include <memory>
#include <new>
#include <limits>

namespace asbind20
{
template <typename T>
constexpr auto script_allocator<T>::allocate(size_type n)
    -> pointer
{
    if(std::is_constant_evaluated())
    {
        std::allocator<T> tmp;
        return tmp.allocate(n);
    }
    else
    {
        if(std::numeric_limits<size_type>::max() / sizeof(T) < n) [[unlikely]]
            detail::throw_<std::bad_array_new_length>();

        void* mem = AS_NAMESPACE_QUALIFIER asAllocMem(n * sizeof(T));
        if(!mem) [[unlikely]]
            asbind20::detail::throw_<std::bad_alloc>();
        return pointer(mem);
    }
}

template <typename T>
constexpr void script_allocator<T>::deallocate(pointer mem, size_type n) noexcept
{
    if(std::is_constant_evaluated())
    {
        std::allocator<T> tmp;
        tmp.deallocate(mem, n);
    }
    else
    {
        (void)n; // unused
        AS_NAMESPACE_QUALIFIER asFreeMem(static_cast<void*>(mem));
    }
}
} // namespace asbind20

namespace asbind20::container
{
inline single::data_type::data_type()
    : ptr(nullptr) {}

inline single::data_type::data_type(data_type&& other) noexcept
{
    // Cast to void* to avoid clangd warning
    std::memcpy(
        static_cast<void*>(this), static_cast<void*>(&other), sizeof(data_type)
    );
    other.ptr = nullptr;
}

inline single::data_type::~data_type()
{
    ASBIND20_ASSERT(ptr == nullptr && "reference not released");
}

inline single::data_type& single::data_type::operator=(data_type&& other) noexcept
{
    if(this == &other) [[unlikely]]
        return *this;

    // Cast to void* to avoid clangd warning
    std::memcpy(
        static_cast<void*>(this), static_cast<void*>(&other), sizeof(data_type)
    );
    other.ptr = nullptr;

    return *this;
}

inline void* single::data_address(data_type& data, int type_id)
{
    ASBIND20_ASSERT(!is_void_type(type_id));

    if(is_primitive_type(type_id))
        return data.primitive;
    else if(is_objhandle(type_id))
        return &data.handle;
    else
        return data.ptr;
}

inline const void* single::data_address(const data_type& data, int type_id)
{
    ASBIND20_ASSERT(!is_void_type(type_id));

    if(is_primitive_type(type_id))
        return data.primitive;
    else if(is_objhandle(type_id))
        return &data.handle;
    else
        return data.ptr;
}

inline void* single::object_ref(const data_type& data) noexcept
{
    return data.ptr;
}

inline bool single::construct(data_type& data, engine_pointer engine, int type_id)
{
    ASBIND20_ASSERT(!is_void_type(type_id));

    if(is_primitive_type(type_id))
    {
        std::memset(data.primitive, 0, 8);
    }
    else if(is_objhandle(type_id))
    {
        data.handle = nullptr;
    }
    else
    {
        void* ptr = engine->CreateScriptObject(
            engine->GetTypeInfoById(type_id)
        );
        if(!ptr) [[unlikely]]
            return false;
        data.ptr = ptr;
    }

    return true;
}

inline bool single::construct(data_type& data, engine_reference engine, int type_id)
{
    return construct(data, std::addressof(engine), type_id);
}

inline bool single::copy_construct(data_type& data, engine_pointer engine, int type_id, const void* ref)
{
    ASBIND20_ASSERT(!is_void_type(type_id));

    if(is_primitive_type(type_id))
    {
        copy_primitive_value(data.primitive, ref, type_id);
    }
    else if(is_objhandle(type_id))
    {
        void* handle = *static_cast<void* const*>(ref);
        data.handle = handle;
        if(handle)
        {
            engine->AddRefScriptObject(
                handle,
                engine->GetTypeInfoById(type_id)
            );
        }
    }
    else
    {
        void* ptr = engine->CreateScriptObjectCopy(
            const_cast<void*>(ref),
            engine->GetTypeInfoById(type_id)
        );
        if(!ptr) [[unlikely]]
            return false;
        data.ptr = ptr;
    }

    return true;
}

inline bool single::copy_construct(data_type& data, engine_reference engine, int type_id, const void* ref)
{
    return copy_construct(data, std::addressof(engine), type_id, ref);
}

inline bool single::copy_assign_from(data_type& data, engine_pointer engine, int type_id, const void* ref)
{
    ASBIND20_ASSERT(!is_void_type(type_id));

    if(is_primitive_type(type_id))
    {
        copy_primitive_value(data.primitive, ref, type_id);
    }
    else if(is_objhandle(type_id))
    {
        auto* ti = engine->GetTypeInfoById(type_id);
        void* handle = *static_cast<void* const*>(ref);

        // Assigning the stored handle to itself is a no-op
        if(data.handle == handle) [[unlikely]]
            return true;

        if(handle)
            engine->AddRefScriptObject(handle, ti);
        if(data.handle)
            engine->ReleaseScriptObject(data.handle, ti);
        data.handle = handle;
    }
    else
    {
        int r = engine->AssignScriptObject(
            data.ptr,
            const_cast<void*>(ref),
            engine->GetTypeInfoById(type_id)
        );
        return r >= 0;
    }

    return true;
}

inline bool single::copy_assign_from(data_type& data, engine_reference engine, int type_id, const void* ref)
{
    return copy_assign_from(data, std::addressof(engine), type_id, ref);
}

inline bool single::copy_assign_to(const data_type& data, engine_pointer engine, int type_id, void* out)
{
    ASBIND20_ASSERT(!is_void_type(type_id));
    ASBIND20_ASSERT(out != nullptr);

    if(is_primitive_type(type_id))
    {
        copy_primitive_value(out, data.primitive, type_id);
    }
    else if(is_objhandle(type_id))
    {
        void** out_handle = static_cast<void**>(out);

        auto* ti = engine->GetTypeInfoById(type_id);

        void* handle = data.handle;
        void* old_handle = *out_handle;

        // Assigning the stored handle to itself is a no-op
        if(old_handle == handle) [[unlikely]]
            return true;

        if(handle)
            engine->AddRefScriptObject(handle, ti);
        *out_handle = handle;
        if(old_handle)
            engine->ReleaseScriptObject(old_handle, ti);
    }
    else
    {
        int r = engine->AssignScriptObject(
            out,
            data.ptr,
            engine->GetTypeInfoById(type_id)
        );

        return r >= 0;
    }

    return true;
}

inline bool single::copy_assign_to(const data_type& data, engine_reference engine, int type_id, void* out)
{
    return copy_assign_to(data, std::addressof(engine), type_id, out);
}

inline void single::destroy(data_type& data, engine_pointer engine, int type_id)
{
    if(is_primitive_type(type_id))
    {
        // Suppressing assertion in destructor
        ASBIND20_ASSERT((data.ptr = nullptr, true));
        return;
    }

    if(!data.ptr)
        return;
    engine->ReleaseScriptObject(
        data.ptr,
        engine->GetTypeInfoById(type_id)
    );
    data.ptr = nullptr;
}

inline void single::destroy(data_type& data, engine_reference engine, int type_id)
{
    destroy(data, std::addressof(engine), type_id);
}

inline void single::enum_refs(const data_type& data, typeinfo_pointer ti)
{
    if(!ti) [[unlikely]]
        return;

    auto flags = ti->GetFlags();
    if(!(flags & AS_NAMESPACE_QUALIFIER asOBJ_GC)) [[unlikely]]
        return;

    if(flags & AS_NAMESPACE_QUALIFIER asOBJ_REF)
    {
        ti->GetEngine()->GCEnumCallback(object_ref(data));
    }
    else if(flags & AS_NAMESPACE_QUALIFIER asOBJ_VALUE)
    {
        ti->GetEngine()->ForwardGCEnumReferences(
            object_ref(data), ti
        );
    }
}

inline void single::enum_refs(const data_type& data, typeinfo_reference ti)
{
    enum_refs(data, std::addressof(ti));
}
} // namespace asbind20::container

#endif
