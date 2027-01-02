/**
 * @file container/small_vector.hpp
 * @author HenryAWE
 * @brief Vector with small size optimization (SSO) for AngelScript object
 */

#ifndef ASBIND20_CONTAINER_SMALL_VECTOR_HPP
#define ASBIND20_CONTAINER_SMALL_VECTOR_HPP

#pragma once

#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <algorithm>
#include "../utility.hpp"
#include "../memory.hpp"
#include "../util/compressed_pair.hpp"
#include "options.hpp"

#ifdef _MSC_VER
#    pragma warning(push)
// structure was padded due to alignment specifier
#    pragma warning(disable : 4324)
#endif

#ifdef __GNUC__
#    pragma GCC diagnostic push
// Suppress false positive warning
#    pragma GCC diagnostic ignored "-Warray-bounds"
#endif

namespace asbind20::container
{
namespace detail
{
    constexpr std::size_t accommodate(std::size_t new_cap, std::size_t current_cap) noexcept
    {
        // TODO: Check a better way from standard and popular libraries
        // If the new capacity is only slightly larger than the current capacity,
        // make the new capacity two times of the current capacity.
        if(new_cap < current_cap * 2)
            new_cap = current_cap * 2;

        return new_cap;
    }

    class small_vector_impl
    {
    protected:
        [[noreturn]]
        static void throw_out_of_range()
        {
            asbind20::detail::throw_<std::out_of_range>("small vector out of range");
        }
    };

    template <typename TypeInfoPolicy>
    struct elem_type_data
    {
        elem_type_data(script_type_id_type tid, typeinfo_pointer t) noexcept
            : ti(t)
        {
            (void)tid; // unused
        }

        // Although having a type info pointer is useless for a primitive element type,
        // it can keep the interface consistent with other types.
        typeinfo_pointer ti;

        [[nodiscard]]
        script_type_id_type get_id() const
        {
            return TypeInfoPolicy::get_type_id(ti);
        }
    };

    // Note that GetTypeInfo APIs may ignore the handle bit, i.e. GetTypeInfoById(type_id)->GetTypeId() may not equal to type_id,
    // so we need to store the type ID separately for typeinfo_identity.
    // See: https://www.gamedev.net/forums/topic/718032-inconsistent-result-of-asiscriptmodule-gettypeinfobydecl-and-gettypeidbydecl/
    template <>
    struct elem_type_data<typeinfo_identity>
    {
        script_type_id_type type_id;
        typeinfo_pointer ti;

        elem_type_data(script_type_id_type tid, typeinfo_pointer t) noexcept
            : type_id(tid), ti(t) {}

        [[nodiscard]]
        script_type_id_type get_id() const
        {
            return type_id;
        }
    };
} // namespace detail

/**
 * @brief Sequential container for AngelScript objects with small size optimization (SSO)
 *
 * @tparam TypeInfoPolicy Type information policy for element type
 * @tparam StaticCapacityBytes Static capacity in bytes.
 *                            Must be aligned with the size of pointer, e.g. `4 * sizeof(void*)`.
 * @tparam Allocator Allocator type which is able to rebind to multiple types.
 *                   Its member `pointer_type` must be compatible with raw pointers.
 *
 * @details Most members have the same meaning as member functions of the same name in `std::vector`
 */
template <
    typeinfo_policy TypeInfoPolicy,
    std::size_t StaticCapacityBytes = 4 * sizeof(void*),
    typename Allocator = script_allocator<void>>
requires(StaticCapacityBytes > 0)
class small_vector
#ifndef ASBIND20_DOXYGEN
    : private detail::small_vector_impl
#endif
{
public:
    static_assert(
        StaticCapacityBytes % sizeof(void*) == 0,
        "static storage size must be aligned with the size of pointer"
    );

    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using allocator_type = Allocator;
    using pointer = void*;
    using const_pointer = const void*;

private:
#if defined(__GNUC__)
#    pragma GCC diagnostic push
#    if __GNUC__ >= 14
#        pragma GCC diagnostic ignored "-Warray-bounds="
#    endif
#endif

    class impl_interface
    {
    public:
        impl_interface(script_type_id_type type_id, typeinfo_pointer ti)
            : m_type_data(type_id, ti) {}

        ~impl_interface() = default;

        engine_pointer get_engine() const
        {
            ASBIND20_ASSERT(m_type_data.ti != nullptr);
            return m_type_data.ti->GetEngine();
        }

        typeinfo_pointer get_type_info() const noexcept
        {
            return m_type_data.ti;
        }

        script_type_id_type elem_type_id() const
        {
            return m_type_data.get_id();
        }

        typeinfo_pointer elem_type_info() const
        {
            return TypeInfoPolicy::get_type_info(m_type_data.ti);
        }

        // The iterator interface only stores an unsigned offset value,
        // so an invalid iterator from script can be reported by host,
        // instead of crashing the application by accessing invalid memory address.
        class iterator_interface
        {
        public:
            iterator_interface() noexcept = default;

            iterator_interface(const iterator_interface&) noexcept = default;

            iterator_interface(size_type off) noexcept
                : m_off(off) {}

            void advance(difference_type diff) noexcept
            {
                if(diff < 0 && static_cast<difference_type>(m_off) + diff < 0) [[unlikely]]
                    m_off = 0; // guard underflow
                else
                    m_off += diff;
            }

            void inc() noexcept
            {
                advance(1);
            }

            void dec() noexcept
            {
                if(m_off == 0) [[unlikely]]
                    return; // Guard underflow
                --m_off;
            }

            size_type get_offset() const noexcept
            {
                return m_off;
            }

        private:
            size_type m_off = 0;
        };

    private:
        detail::elem_type_data<TypeInfoPolicy> m_type_data;
    };

    // Base interface for all primitive types with determined type ID,
    // which means this base class is not designed for enums.
    template <script_type_id_type TypeId>
    class impl_primitive_base : public impl_interface
    {
    public:
        using impl_interface::impl_interface;

        script_type_id_type elem_type_id() const noexcept
        {
            ASBIND20_ASSERT(impl_interface::elem_type_id() == TypeId);
            return TypeId;
        }
    };

    // Element storage
    template <typename ValueType, typename Base>
    class impl_storage : public Base
    {
    public:
        using value_type = ValueType;
        using pointer = value_type*;
        using const_pointer = const value_type*;

        using allocator_type = typename std::allocator_traits<Allocator>::
            template rebind_alloc<value_type>;

        using alloc_traits = std::allocator_traits<allocator_type>;

        template <typename... Args>
        impl_storage(Args&&... args)
            : Base(std::forward<Args>(args)...)
        {
            m_p_begin = get_static_storage();
            m_p_end = m_p_begin;
            m_p_capacity = m_p_begin + max_static_size();
        }

        ~impl_storage()
        {
            deallocate_if_nonstatic(m_p_begin, capacity());
        }

        void from_ilist(script_init_list_repeat ilist)
        {
            ASBIND20_ASSERT(size() == 0);
            reserve(ilist.size());

            value_type* p_elem = static_cast<value_type*>(ilist.data());
            for(size_type i = 0; i < static_cast<size_type>(ilist.size()); ++i)
            {
                *m_p_end = *p_elem;
                ++m_p_end;
                ++p_elem;
            }
        }

    protected:
        void copy_from_impl(const impl_storage& other) noexcept
        {
            ASBIND20_ASSERT(capacity() >= other.size());

            size_type new_size = other.size();
            std::memcpy(
                m_p_begin,
                other.m_p_begin,
                new_size * sizeof(value_type)
            );
            m_p_end += new_size;
        }

    public:
        // For implementing copy constructor
        void copy_from(const impl_storage& other)
        {
            ASBIND20_ASSERT(this->size() == 0);
            ASBIND20_ASSERT(this != &other);
            if(other.size() == 0)
                return;
            reserve(other.size());

            copy_from_impl(other);
        }

    protected:
        void exchange_ptrs(impl_storage& other) noexcept
        {
            ASBIND20_ASSERT(other.is_nonstatic());

            const pointer other_ptr = other.get_static_storage();
            m_p_begin = std::exchange(other.m_p_begin, other_ptr);
            m_p_end = std::exchange(other.m_p_end, other_ptr);
            m_p_capacity = std::exchange(
                other.m_p_capacity, other_ptr + other.static_capacity()
            );
        }

    public:
        // For implementing move constructor
        void take_own(impl_storage& other) noexcept
        {
            ASBIND20_ASSERT(this->size() == 0);
            ASBIND20_ASSERT(this != &other);
            if(other.size() == 0)
                return;

            if(other.is_nonstatic())
            {
                exchange_ptrs(other);
                return;
            }

            // For primitive types,
            // this won't erase the existing data in container.
            // Object types need another implementation. (see below)
            copy_from_impl(other);
        }

        static constexpr size_type max_static_size() noexcept
        {
            return StaticCapacityBytes / sizeof(value_type);
        }

        bool is_nonstatic() const noexcept
        {
            return m_p_begin != get_static_storage();
        }

        constexpr size_type static_capacity() const noexcept
        {
            return max_static_size();
        }

        size_type capacity() const noexcept
        {
            return m_p_capacity - m_p_begin;
        }

        size_type size() const noexcept
        {
            return m_p_end - m_p_begin;
        }

        void* value_ref_at(size_type idx) const noexcept
        {
            if(idx >= size())
                return nullptr;
            return &m_p_begin[idx];
        }

        void* data_at(size_type idx) const noexcept
        {
            return m_p_begin + idx;
        }

        void* data() const noexcept
        {
            return m_p_begin;
        }

        void reserve(size_type new_cap)
        {
            if(new_cap <= capacity())
                return;

            ASBIND20_ASSERT(new_cap > static_capacity());
            new_cap = detail::accommodate(new_cap, capacity());
            size_type current_size = size();
            pointer tmp = alloc_traits::allocate(
                my_alloc(), new_cap
            );
            std::memcpy(tmp, m_p_begin, current_size * sizeof(value_type));

            deallocate_if_nonstatic(m_p_begin, capacity());

            m_p_begin = tmp;
            m_p_end = m_p_begin + current_size;
            m_p_capacity = m_p_begin + new_cap;
        }

        void shrink_to_fit()
        {
            if(m_p_begin == get_static_storage())
                return;

            size_type current_size = size();
            if(current_size <= static_capacity())
            {
                std::memcpy(
                    get_static_storage(),
                    m_p_begin,
                    current_size * sizeof(value_type)
                );
                deallocate_if_nonstatic(m_p_begin, capacity());
                m_p_begin = get_static_storage();
                m_p_end = m_p_begin + current_size;
                m_p_capacity = m_p_begin + static_capacity();
            }
            else
            {
                pointer tmp = alloc_traits::allocate(
                    my_alloc(), current_size
                );
                std::memcpy(
                    tmp,
                    m_p_begin,
                    current_size * sizeof(value_type)
                );
                deallocate_if_nonstatic(m_p_begin, capacity());

                m_p_begin = tmp;
                m_p_end = m_p_begin + current_size;
                m_p_capacity = m_p_begin + current_size;
            }
        }

        void resize(size_type new_size)
        {
            size_type old_size = size();
            if(new_size == old_size)
                return;
            else if(new_size == 0)
            {
                clear();
                return;
            }

            if(new_size > old_size)
            {
                reserve(new_size);
                size_type new_elems = new_size - old_size;
                std::memset(
                    m_p_end,
                    0,
                    new_elems * sizeof(value_type)
                );
                m_p_end += new_elems;
            }
            else
            {
                m_p_end = m_p_begin + new_size;
            }
        }

        void clear() noexcept
        {
            m_p_end = m_p_begin;
        }

        void push_back(const void* ref)
        {
            // `ref` may point into our own storage, so snapshot the value
            // before reserve() possibly reallocates (and frees) the buffer.
            value_type value = *static_cast<const value_type*>(ref);
            reserve(size() + 1);
            emplace_back_impl(value);
        }

        void emplace_back()
        {
            reserve(size() + 1);
            emplace_back_impl(value_type());
        }

        void push_back_n(size_type n, const void* ref)
        {
            // `ref` may point into our own storage, so snapshot the value
            // before reserve() possibly reallocates (and frees) the buffer.
            value_type value = *static_cast<const value_type*>(ref);
            reserve(size() + n);
            m_p_end = std::fill_n(
                m_p_end, n, value
            );
        }

        void emplace_back_n(size_type n)
        {
            reserve(size() + n);
            m_p_end = std::fill_n(
                m_p_end, n, value_type()
            );
        }

        void pop_back() noexcept
        {
            if(this->size() == 0)
                return;
            --m_p_end;
        }

        void insert_one(size_type where, const void* ref)
        {
            if(size_type current_size = size(); where > current_size)
                throw_out_of_range();

            // `ref` may point into our own storage.
            // Snapshot the value before the buffer is shifted or reallocated
            value_type value = *static_cast<const value_type*>(ref);

            if(where == size())
            {
                reserve(size() + 1);
                emplace_back_impl(value);
                return;
            }

            if(size() + 1 <= capacity())
            {
                pointer p_where = m_p_begin + where;
                size_type elem_to_move = m_p_end - p_where;
                std::memmove(
                    p_where + 1,
                    p_where,
                    elem_to_move * sizeof(value_type)
                );
                ++m_p_end;
                *p_where = value;
            }
            else
            {
                size_type new_cap = detail::accommodate(size() + 1, capacity());
                size_type current_size = size();
                pointer tmp = alloc_traits::allocate(
                    my_alloc(), new_cap
                );

                std::memcpy(
                    tmp, m_p_begin, where * sizeof(value_type)
                );
                *(tmp + where) = value;
                std::memcpy(
                    tmp + where + 1,
                    m_p_begin + where,
                    (current_size - where) * sizeof(value_type)
                );

                deallocate_if_nonstatic(m_p_begin, capacity());

                m_p_begin = tmp;
                m_p_end = m_p_begin + current_size + 1;
                m_p_capacity = m_p_begin + new_cap;
            }
        }

        void erase_n(size_type start, size_type n)
        {
            if(start >= size())
                throw_out_of_range();

            n = std::min(size() - start, n);
            if(n == 0) [[unlikely]]
                return;
            else if(n == size())
            {
                ASBIND20_ASSERT(start == 0);
                clear();
                return;
            }

            pointer p_start = m_p_begin + start;
            size_type elem_to_move = size() - start - n;
            std::memmove(
                p_start,
                p_start + n,
                elem_to_move * sizeof(value_type)
            );
            m_p_end -= n;
        }

        void assign_one(size_type where, const void* ref)
        {
            if(where >= size())
                throw_out_of_range();
            m_p_begin[where] = *static_cast<const value_type*>(ref);
        }

        // Move element to the end of buffer for erasing it later
        void remove_one(size_type where)
        {
            if(where >= size())
                throw_out_of_range();

            value_type tmp = m_p_begin[where];
            size_type elem_to_move = size() - where - 1;
            std::memmove(
                m_p_begin + where,
                m_p_begin + where + 1,
                elem_to_move * sizeof(value_type)
            );
            *(m_p_end - 1) = tmp;
        }

        void reverse(size_type start, size_type n)
        {
            if(start >= size())
                throw_out_of_range();
            n = std::min(size() - start, n);
            if(n == 0) [[unlikely]]
                return;

            std::reverse(
                m_p_begin + start,
                m_p_begin + start + n
            );
        }

        // Placeholder
        void enum_refs() {}

    protected:
        pointer get_static_storage() noexcept
        {
            return reinterpret_cast<pointer>(m_internal.first());
        }

        const_pointer get_static_storage() const noexcept
        {
            return reinterpret_cast<const_pointer>(m_internal.first());
        }

        allocator_type& my_alloc() noexcept
        {
            return m_internal;
        }

        // Deallocate the memory if it's dynamically allocated
        void deallocate_if_nonstatic(pointer p, size_type n) noexcept
        {
            if(p == get_static_storage())
                return;
            alloc_traits::deallocate(my_alloc(), p, n);
        }

        void emplace_back_impl(value_type val) noexcept
        {
            ASBIND20_ASSERT(capacity() - size() >= 1);
            *m_p_end = val;
            ++m_p_end;
        }

        pointer m_p_begin;
        pointer m_p_end;
        pointer m_p_capacity;

        // Static storage and allocator
        using internal_data_type = util::compressed_pair<
            std::byte[StaticCapacityBytes],
            allocator_type>;

        alignas(value_type) internal_data_type m_internal;
    };

    template <script_type_id_type TypeId>
    using impl_primitive = impl_storage<primitive_type_of_t<TypeId>, impl_primitive_base<TypeId>>;
    using impl_enum = impl_storage<compat::script_enum_value_type, impl_interface>;

    // Storage implementation for script objects and handles.
    // It not only handles the memory of elements,
    // but also manages their lifetime.
    template <bool IsHandle>
    class impl_object :
        public impl_storage<void*, impl_interface>
    {
        using my_base = impl_storage<void*, impl_interface>;

    public:
        using value_type = void*;
        using pointer = void**;
        using const_pointer = void* const*;
        using allocator_type = typename my_base::allocator_type;

        using alloc_traits = std::allocator_traits<allocator_type>;

        using my_base::my_base;

        ~impl_object()
        {
            clear();
        }

        void from_ilist(script_init_list_repeat ilist)
        {
            ASBIND20_ASSERT(this->size() == 0);

            typeinfo_pointer subtype_ti = this->elem_type_info();
            auto flags = subtype_ti->GetFlags();
            if constexpr(!IsHandle)
            {
                if(flags & AS_NAMESPACE_QUALIFIER asOBJ_VALUE)
                {
                    this->reserve(ilist.size());

                    engine_pointer engine = subtype_ti->GetEngine();
                    size_type elem_size = subtype_ti->GetSize();
                    auto* p_elem = static_cast<std::byte*>(ilist.data());
                    for(size_type i = 0; i < static_cast<size_type>(ilist.size()); ++i)
                    {
                        *this->m_p_end = engine->CreateScriptObjectCopy(p_elem, subtype_ti);
                        ++this->m_p_end;
                        p_elem += elem_size;
                    }

                    return;
                }
            }

            my_base::from_ilist(ilist);
            // Set the original list to 0, preventing it from being double freed.
            std::memset(ilist.data(), 0, ilist.size() * sizeof(void*));
        }

        void copy_from(const impl_object& other)
        {
            ASBIND20_ASSERT(this->size() == 0);
            ASBIND20_ASSERT(this != &other);
            this->reserve(other.size());

            typeinfo_pointer ti = this->elem_type_info();
            ASBIND20_ASSERT(ti != nullptr);
            engine_pointer engine = ti->GetEngine();

            for(size_type i = 0; i < other.size(); ++i)
            {
                void* src = other.value_ref_at(i);
                if constexpr(IsHandle)
                {
                    // value_ref_at() returns the address of the stored handle
                    src = src ? *static_cast<void**>(src) : nullptr;
                }

                void* obj = copy_obj_impl(engine, ti, src);
                if constexpr(!IsHandle)
                {
                    if(!obj) [[unlikely]]
                        return; // script exception
                }
                this->emplace_back_impl(obj);
            }
        }

        // For implementing move constructor
        void take_own(impl_object& other) noexcept
        {
            ASBIND20_ASSERT(this->size() == 0);
            ASBIND20_ASSERT(this != &other);
            if(other.size() == 0)
                return;

            if(other.is_nonstatic())
            {
                this->exchange_ptrs(other);
                return;
            }

            this->copy_from_impl(other);
            // Reset the another container
            other.m_p_end = other.m_p_begin;
        }

        void* value_ref_at(size_type idx) const
        {
            if(idx >= this->size())
                return nullptr;
            if constexpr(IsHandle)
                return &this->m_p_begin[idx];
            else
                return this->m_p_begin[idx];
        }

        void resize(size_type new_size)
        {
            size_type old_size = this->size();
            if(new_size == old_size)
                return;
            if(new_size == 0)
            {
                clear();
                return;
            }
            if(new_size <= old_size)
            {
                erase_n(new_size, size_type(-1));
                return;
            }

            this->reserve(new_size);
            size_type new_elems = new_size - old_size;

            if constexpr(IsHandle)
            {
                std::memset(
                    this->m_p_end,
                    0,
                    new_elems * sizeof(value_type)
                );
                this->m_p_end += new_elems;
            }
            else
            {
                typeinfo_pointer ti = this->elem_type_info();
                engine_pointer engine = ti->GetEngine();
                ASBIND20_ASSERT(ti != nullptr);

                for(size_type i = 0; i < new_elems; ++i)
                {
                    void* obj = engine->CreateScriptObject(ti);
                    if(!obj) [[unlikely]]
                        break; // exception
                    *this->m_p_end = obj;
                    ++this->m_p_end;
                }
            }
        }

        void clear() noexcept
        {
            release_obj_n(this->m_p_begin, this->size());
            this->m_p_end = this->m_p_begin;
        }

        void push_back(const void* ref)
        {
            // `ref` may point at a slot inside our own storage, so resolve it
            // before reserve() possibly reallocates (and frees) the buffer.
            void* src = ref_to_obj(ref);

            this->reserve(this->size() + 1);

            void* obj = copy_obj(src);
            if constexpr(!IsHandle)
            {
                if(!obj) [[unlikely]]
                    return; // exception
            }

            *this->m_p_end = obj;
            ++this->m_p_end;
        }

        void emplace_back()
        {
            if constexpr(IsHandle)
            {
                my_base::emplace_back();
            }
            else
            {
                this->reserve(this->size() + 1);
                typeinfo_pointer ti = this->elem_type_info();
                ASBIND20_ASSERT(ti != nullptr);

                void* obj = ti->GetEngine()->CreateScriptObject(ti);
                if(!obj) [[unlikely]]
                    return; // exception
                *this->m_p_end = obj;
                ++this->m_p_end;
            }
        }

        void push_back_n(size_type n, const void* ref)
        {
            // `ref` may point at a slot inside our own storage, so resolve it
            // before reserve() possibly reallocates (and frees) the buffer.
            void* src = ref_to_obj(ref);

            this->reserve(this->size() + n);
            typeinfo_pointer ti = this->elem_type_info();
            engine_pointer engine = ti->GetEngine();

            for(size_type i = 0; i < n; ++i)
            {
                void* obj = copy_obj_impl(engine, ti, src);
                if constexpr(!IsHandle)
                {
                    if(!obj) [[unlikely]]
                        break; // script exception raised
                }
                *this->m_p_end = obj;

                ++this->m_p_end;
            }
        }

        void emplace_back_n(size_type n)
        {
            if constexpr(IsHandle)
            {
                my_base::emplace_back_n(n);
            }
            else
            {
                this->reserve(this->size() + n);
                typeinfo_pointer ti = this->elem_type_info();
                engine_pointer engine = ti->GetEngine();
                ASBIND20_ASSERT(ti != nullptr);

                for(size_type i = 0; i < n; ++i)
                {
                    void* obj = engine->CreateScriptObject(ti);
                    if(!obj) [[unlikely]]
                        return; // script exception raised
                    *this->m_p_end = obj;
                    ++this->m_p_end;
                }
            }
        }

        void pop_back() noexcept
        {
            if(this->size() == 0)
                return;

            typeinfo_pointer ti = this->elem_type_info();
            ASBIND20_ASSERT(ti != nullptr);

            void* obj = *(this->m_p_end - 1);
            if constexpr(IsHandle)
                ASBIND20_ASSERT(obj != nullptr);
            if(obj)
                ti->GetEngine()->ReleaseScriptObject(obj, ti);

            --this->m_p_end;
        }

        void insert_one(size_type where, const void* ref)
        {
            if(size_type current_size = this->size(); where > current_size)
                throw_out_of_range();
            else if(where == current_size)
            {
                this->impl_object::push_back(ref);
                return;
            }

            void* obj = copy_obj(ref_to_obj(ref));
            if(!IsHandle)
            {
                if(!obj) [[unlikely]] // exception in copy constructor
                    return;
            }

            if(this->size() + 1 <= this->capacity())
            {
                pointer p_where = this->m_p_begin + where;
                size_type elem_to_move = this->m_p_end - p_where;
                std::memmove(
                    p_where + 1,
                    p_where,
                    elem_to_move * sizeof(value_type)
                );
                ++this->m_p_end;
                *p_where = obj;
            }
            else
            {
                size_type new_cap = detail::accommodate(this->size() + 1, this->capacity());
                size_type current_size = this->size();
                pointer tmp = alloc_traits::allocate(
                    this->my_alloc(), new_cap
                );

                std::memcpy(
                    tmp, this->m_p_begin, where * sizeof(value_type)
                );
                *(tmp + where) = obj;
                std::memcpy(
                    tmp + where + 1,
                    this->m_p_begin + where,
                    (current_size - where) * sizeof(value_type)
                );

                this->deallocate_if_nonstatic(
                    this->m_p_begin, this->capacity()
                );

                this->m_p_begin = tmp;
                this->m_p_end = this->m_p_begin + current_size + 1;
                this->m_p_capacity = this->m_p_begin + new_cap;
            }
        }

        void erase_n(size_type start, size_type n)
        {
            if(start >= this->size()) [[unlikely]]
                throw_out_of_range();

            n = std::min(this->size() - start, n);
            if(n == 0) [[unlikely]]
                return;
            else if(n == this->size())
            {
                ASBIND20_ASSERT(start == 0);
                clear();
                return;
            }

            void** p_start = this->m_p_begin + start;
            release_obj_n(p_start, n);
            size_type elem_to_move = this->size() - start - n;
            std::memmove(
                p_start,
                p_start + n,
                elem_to_move * sizeof(void*)
            );
            this->m_p_end -= n;
        }

        void assign_one(size_type where, const void* ref)
        {
            if(where >= this->size())
                throw_out_of_range();

            assign_obj(this->m_p_begin[where], ref_to_obj(ref));
        }

        void enum_refs()
        {
            typeinfo_pointer ti = this->elem_type_info();
            auto* engine = ti->GetEngine();

            auto flags = ti->GetFlags();
            if(flags & AS_NAMESPACE_QUALIFIER asOBJ_REF)
            {
                for(auto it = this->m_p_begin; it != this->m_p_end; ++it)
                {
                    void* obj = *it;
                    if(!obj)
                        continue;
                    engine->GCEnumCallback(obj);
                }
            }
            else if(
                (flags & AS_NAMESPACE_QUALIFIER asOBJ_VALUE) &&
                (flags & AS_NAMESPACE_QUALIFIER asOBJ_GC)
            )
            {
                for(auto it = this->m_p_begin; it != this->m_p_end; ++it)
                {
                    void* obj = *it;
                    if(!obj)
                        continue;
                    engine->ForwardGCEnumReferences(obj, ti);
                }
            }
        }

    private:
        // Convert the reference to argument from AngelScript to the actual object.
        // For the handle type, the pointer cannot be null.
        static void* ref_to_obj(const void* ref) noexcept
        {
            if constexpr(IsHandle)
            {
                ASBIND20_ASSERT(ref != nullptr);
                return *static_cast<void* const*>(ref);
            }
            else
                return const_cast<void*>(ref);
        }

        // NOTE: Call ref_to_obj to convert the pointer at first!
        static void* copy_obj_impl(
            engine_pointer engine,
            typeinfo_pointer ti,
            void* obj
        )
        {
            if constexpr(IsHandle)
            {
                if(!obj)
                    return nullptr;
                engine->AddRefScriptObject(obj, ti);
                return obj;
            }
            else
            {
                ASBIND20_ASSERT(obj != nullptr);
                return engine->CreateScriptObjectCopy(obj, ti);
            }
        }

        // NOTE: Call ref_to_obj to convert the pointer at first!
        void* copy_obj(void* obj) const
        {
            typeinfo_pointer ti = this->elem_type_info();
            engine_pointer engine = ti->GetEngine();
            ASBIND20_ASSERT(ti != nullptr);

            return copy_obj_impl(engine, ti, obj);
        }

        // NOTE: Call ref_to_obj to convert the pointer at first!
        void assign_obj(void*& dst, void* obj)
        {
            typeinfo_pointer ti = this->elem_type_info();
            engine_pointer engine = ti->GetEngine();

            if(dst)
            {
                if constexpr(IsHandle)
                {
                    // Assigning an element to itself is a no-op
                    if(dst == obj) [[unlikely]]
                        return;

                    void* old_obj = dst;
                    engine->AddRefScriptObject(obj, ti);
                    dst = obj;
                    engine->ReleaseScriptObject(old_obj, ti);
                }
                else
                {
                    engine->AssignScriptObject(dst, obj, ti);
                }
            }
            else
            {
                if constexpr(IsHandle)
                {
                    engine->AddRefScriptObject(obj, ti);
                    dst = obj;
                }
                else
                {
                    ASBIND20_ASSERT(obj != nullptr);
                    dst = engine->CreateScriptObjectCopy(obj, ti);
                }
            }
        }

        void release_obj_n(void** objs, size_type n) const noexcept
        {
            typeinfo_pointer ti = this->elem_type_info();
            engine_pointer engine = ti->GetEngine();
            for(size_type i = 0; i < n; ++i)
            {
                void* obj = objs[i];
                if(!obj)
                    continue;
                engine->ReleaseScriptObject(obj, ti);
            }
        }
    };

#if defined(__GNUC__)
#    pragma GCC diagnostic pop
#endif

    // clang-format off
    // The inline storage must be large enough for every implementation
    static constexpr std::size_t impl_storage_size = std::max({
            sizeof(impl_enum),
            sizeof(impl_object<false>),
            sizeof(impl_primitive<AS_NAMESPACE_QUALIFIER asTYPEID_UINT64>),
            sizeof(impl_primitive<AS_NAMESPACE_QUALIFIER asTYPEID_DOUBLE>)
        });
    // clang-format on

    static_assert(
        impl_storage_size >= sizeof(impl_primitive<AS_NAMESPACE_QUALIFIER asTYPEID_DOUBLE>),
        "inline storage must fit the largest primitive implementation"
    );

    alignas(std::max_align_t) std::byte m_impl_data[impl_storage_size];

    impl_interface& impl() noexcept
    {
        return *reinterpret_cast<impl_interface*>(m_impl_data);
    }

    const impl_interface& impl() const noexcept
    {
        return *reinterpret_cast<const impl_interface*>(m_impl_data);
    }

    template <typename Visitor>
    decltype(auto) visit_impl(Visitor&& vis)
    {
        auto type_id = element_type_id();
        auto& base = impl();

        if(is_primitive_type(type_id))
        {
            ASBIND20_ASSERT(!is_void_type(type_id));

            switch(type_id)
            {
#define ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(as_type_id)                \
case AS_NAMESPACE_QUALIFIER as_type_id:                                       \
    return vis(                                                               \
        static_cast<impl_primitive<AS_NAMESPACE_QUALIFIER as_type_id>&>(base) \
    )

                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_BOOL);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT8);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT16);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT32);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT64);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT8);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT16);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT32);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT64);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_FLOAT);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_DOUBLE);

#undef ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE

            default:
                ASBIND20_ASSERT(is_enum_type(type_id));
                return vis(
                    static_cast<impl_enum&>(base)
                );
            }
        }
        else
        {
            if(is_objhandle(type_id))
            {
                return vis(
                    static_cast<impl_object<true>&>(base)
                );
            }
            else
            {
                return vis(
                    static_cast<impl_object<false>&>(base)
                );
            }
        }
    }

    template <typename Visitor>
    decltype(auto) visit_impl(Visitor&& vis) const
    {
        auto type_id = element_type_id();
        const auto& base = impl();

        if(is_primitive_type(type_id))
        {
            ASBIND20_ASSERT(!is_void_type(type_id));

            switch(type_id)
            {
#define ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(as_type_id)                      \
case AS_NAMESPACE_QUALIFIER as_type_id:                                             \
    return vis(                                                                     \
        static_cast<const impl_primitive<AS_NAMESPACE_QUALIFIER as_type_id>&>(base) \
    )

                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_BOOL);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT8);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT16);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT32);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_INT64);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT8);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT16);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT32);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_UINT64);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_FLOAT);
                ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE(asTYPEID_DOUBLE);

#undef ASBIND20_CONTAINER_SMALL_VECTOR_VISIT_CASE

            default:
                ASBIND20_ASSERT(is_enum_type(type_id));
                return vis(
                    static_cast<const impl_enum&>(base)
                );
            }
        }
        else
        {
            if(is_objhandle(type_id))
            {
                return vis(
                    static_cast<const impl_object<true>&>(base)
                );
            }
            else
            {
                return vis(
                    static_cast<const impl_object<false>&>(base)
                );
            }
        }
    }

    template <typename... Args>
    void init_impl(
        script_type_id_type type_id, typeinfo_pointer ti, script_init_list_repeat* ilist = nullptr
    )
    {
        ASBIND20_ASSERT(!is_void_type(type_id));

        auto helper = [&]<typename ImplType>(std::in_place_type_t<ImplType>)
        {
            new(m_impl_data) ImplType(type_id, ti);
            if(ilist)
                reinterpret_cast<ImplType*>(m_impl_data)->from_ilist(*ilist);
        };

        if(!is_primitive_type(type_id))
        {
            if(is_objhandle(type_id))
                helper(std::in_place_type<impl_object<true>>);
            else
                helper(std::in_place_type<impl_object<false>>);
            return;
        }

        switch(type_id)
        {
#define ASBIND20_SMALL_VECTOR_IMPL_CASE(as_type_id)                                \
case AS_NAMESPACE_QUALIFIER as_type_id:                                            \
    helper(std::in_place_type<impl_primitive<AS_NAMESPACE_QUALIFIER as_type_id>>); \
    break

            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_BOOL);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_INT8);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_INT16);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_INT32);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_INT64);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_UINT8);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_UINT16);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_UINT32);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_UINT64);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_FLOAT);
            ASBIND20_SMALL_VECTOR_IMPL_CASE(asTYPEID_DOUBLE);

        default:
            ASBIND20_ASSERT(is_enum_type(type_id));
            helper(std::in_place_type<impl_enum>);
            break;

#undef ASBIND20_SMALL_VECTOR_IMPL_CASE
        }
    }

public:
    small_vector() = delete;

    ~small_vector()
    {
        visit_impl(
            []<typename ImplType>(ImplType& impl)
            {
                impl.~ImplType();
            }
        );
    }

    small_vector(const small_vector& other)
    {
        init_impl(other.element_type_id(), other.get_type_info());
        visit_impl(
            [&]<typename ImplType>(ImplType& impl)
            { impl.copy_from(static_cast<const ImplType&>(other.impl())); }
        );
    }

    small_vector(small_vector&& other) noexcept
    {
        init_impl(other.element_type_id(), other.get_type_info());
        visit_impl(
            [&]<typename ImplType>(ImplType& impl)
            { impl.take_own(static_cast<ImplType&>(other.impl())); }
        );
    }

    explicit small_vector(typeinfo_pointer ti)
    {
        init_impl(
            TypeInfoPolicy::get_type_id(ti), ti
        );
    }

    small_vector(
        typeinfo_pointer ti, script_init_list_repeat ilist
    )
    {
        init_impl(
            TypeInfoPolicy::get_type_id(ti), ti, &ilist
        );
    }

    small_vector(engine_pointer engine, script_type_id_type type_id)
    {
        if(is_primitive_type(type_id) && !is_enum_type(type_id))
            init_impl(type_id, nullptr);
        else
        {
            ASBIND20_ASSERT(engine != nullptr);
            typeinfo_pointer ti = engine->GetTypeInfoById(type_id);
            ASBIND20_ASSERT(ti != nullptr);
            init_impl(type_id, ti);
        }
    }

    small_vector(engine_reference engine, script_type_id_type type_id)
        : small_vector(std::addressof(engine), type_id)
    {}

    template <script_engine_pointer_like Engine>
    small_vector(const Engine& engine, script_type_id_type type_id)
        : small_vector(engine.get(), type_id)
    {}

    /**
     * @name Type information
     */

    /// @{

    [[nodiscard]]
    typeinfo_pointer get_type_info() const noexcept
    {
        return impl().get_type_info();
    }

    [[nodiscard]]
    typeinfo_pointer element_type_info() const
    {
        return TypeInfoPolicy::get_type_info(get_type_info());
    }

    [[nodiscard]]
    script_type_id_type element_type_id() const
    {
        return impl().elem_type_id();
    }

    /// @}

    /**
     * @name Capacity
     */

    /// @{

    [[nodiscard]]
    size_type static_capacity() const noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.static_capacity(); }
        );
    }

    [[nodiscard]]
    size_type capacity() const noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.capacity(); }
        );
    }

    void reserve(size_type new_cap)
    {
        return visit_impl(
            [new_cap](auto& impl)
            { return impl.reserve(new_cap); }
        );
    }

    void shrink_to_fit()
    {
        return visit_impl(
            [](auto& impl)
            { return impl.shrink_to_fit(); }
        );
    }

    [[nodiscard]]
    size_type size() const noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.size(); }
        );
    }

    [[nodiscard]]
    bool empty() const noexcept
    {
        return size() == 0;
    }

    /// @}

    /**
     * @name Element access
     */

    /// @{

    [[nodiscard]]
    void* data() noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.data(); }
        );
    }

    [[nodiscard]]
    const void* data() const noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.data(); }
        );
    }

    void* operator[](size_type idx) noexcept
    {
        return visit_impl(
            [idx](auto& impl)
            { return impl.value_ref_at(idx); }
        );
    }

    const void* operator[](size_type idx) const noexcept
    {
        return visit_impl(
            [idx](auto& impl)
            { return impl.value_ref_at(idx); }
        );
    }

    /// @}

    /**
     * @name Iterators of small vector
     */

    /// @{

    class iterator;

    /**
     * @brief Const iterator of small vector
     */
    class const_iterator
#ifndef ASBIND20_DOXYGEN
        : private impl_interface::iterator_interface
#endif
    {
        friend iterator;
        friend small_vector;

    public:
        using value_type = const void*;
        using iterator_category = std::random_access_iterator_tag;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using pointer = const void*;
        using reference = const void*;
        using const_reference = const void*;

        const_iterator() noexcept = default;

        const_iterator(const const_iterator&) noexcept = default;

    private:
        const_iterator(const small_vector* p_vec, size_type off) noexcept
            : impl_interface::iterator_interface(off), m_p_vec(p_vec) {}

    public:
        reference operator*() const noexcept
        {
            if(!m_p_vec) [[unlikely]]
                return nullptr;
            return (*m_p_vec)[this->get_offset()];
        }

        bool operator==(const const_iterator& rhs) const noexcept
        {
            ASBIND20_ASSERT(this->get_container() == rhs.get_container());
            return this->get_offset() == rhs.get_offset();
        }

        std::strong_ordering operator<=>(const const_iterator& rhs) const noexcept
        {
            ASBIND20_ASSERT(this->get_container() == rhs.get_container());
            return this->get_offset() <=> rhs.get_offset();
        }

        const_iterator& operator++() noexcept
        {
            this->inc();
            return *this;
        }

        const_iterator& operator--() noexcept
        {
            this->dec();
            return *this;
        }

        const_iterator operator++(int) noexcept
        {
            const_iterator tmp(*this);
            ++*this;
            return tmp;
        }

        const_iterator operator--(int) noexcept
        {
            const_iterator tmp(*this);
            --*this;
            return tmp;
        }

        const_iterator& operator+=(difference_type diff) noexcept
        {
            this->advance(diff);
            return *this;
        }

        const_iterator& operator-=(difference_type diff) noexcept
        {
            this->advance(-diff);
            return *this;
        }

        friend const_iterator operator+(const_iterator lhs, difference_type rhs) noexcept
        {
            return lhs += rhs;
        }

        friend const_iterator operator+(difference_type lhs, const_iterator rhs) noexcept
        {
            return rhs += lhs;
        }

        friend difference_type operator-(const_iterator lhs, const_iterator rhs) noexcept
        {
            ASBIND20_ASSERT(lhs.get_container() == rhs.get_container());
            return static_cast<difference_type>(lhs.get_offset()) -
                   static_cast<difference_type>(rhs.get_offset());
        }

        friend const_iterator operator-(const_iterator lhs, difference_type rhs) noexcept
        {
            return lhs -= rhs;
        }

        [[nodiscard]]
        reference operator[](difference_type off) const noexcept
        {
            const_iterator tmp = *this + off;
            return *tmp;
        }

        [[nodiscard]]
        const small_vector* get_container() const noexcept
        {
            return m_p_vec;
        }

        explicit operator bool() const noexcept
        {
            return m_p_vec != nullptr;
        }

    private:
        const small_vector* m_p_vec = nullptr;
    };

    const_iterator cbegin() const noexcept
    {
        return const_iterator(this, 0);
    }

    const_iterator cend() const noexcept
    {
        return const_iterator(this, size());
    }

    const_iterator begin() const noexcept
    {
        return cbegin();
    }

    const_iterator end() const noexcept
    {
        return cend();
    }

    /// @}

    /**
     * @name Modifiers
     */

    /// @{

    /**
     * @brief Resize the vector
     * If new size is greater than the old size, new elements will be default constructed.
     *
     * @param new_size New size
     */
    void resize(size_type new_size)
    {
        return visit_impl(
            [new_size](auto& impl)
            { return impl.resize(new_size); }
        );
    }

    /**
     * @brief Clear stored elements
     *
     * @note This method won't deallocate memory
     */
    void clear() noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.clear(); }
        );
    }

    void push_back(const void* ref)
    {
        return visit_impl(
            [ref](auto& impl)
            { return impl.push_back(ref); }
        );
    }

    void emplace_back()
    {
        return visit_impl(
            [](auto& impl)
            { return impl.emplace_back(); }
        );
    }

    void push_back_n(size_type n, const void* ref)
    {
        return visit_impl(
            [n, ref](auto& impl)
            { return impl.push_back_n(n, ref); }
        );
    }

    void emplace_back_n(size_type n)
    {
        return visit_impl(
            [n](auto& impl)
            { return impl.emplace_back_n(n); }
        );
    }

    void pop_back() noexcept
    {
        return visit_impl(
            [](auto& impl)
            { return impl.pop_back(); }
        );
    }

    void insert(size_type where, const void* ref)
    {
        return visit_impl(
            [where, ref](auto& impl)
            { return impl.insert_one(where, ref); }
        );
    }

    void insert(const_iterator where, const void* ref)
    {
        ASBIND20_ASSERT(this == where.get_container());
        this->insert(where.get_offset(), ref);
    }

    void erase(size_type where, size_type count)
    {
        return visit_impl(
            [where, count](auto& impl)
            { return impl.erase_n(where, count); }
        );
    }

    void erase(size_type where)
    {
        this->erase(where, 1);
    }

    void erase(const_iterator start, const_iterator stop)
    {
        ASBIND20_ASSERT(this == start.get_container());
        ASBIND20_ASSERT(this == stop.get_container());
        difference_type diff = stop - start;
        if(diff < 0) [[unlikely]]
            return;
        this->erase(start.get_offset(), static_cast<size_type>(diff));
    }

    void erase(const_iterator where)
    {
        ASBIND20_ASSERT(this == where.get_container());
        this->erase(where.get_offset(), 1);
    }

    size_type remove(size_type where)
    {
        visit_impl(
            [where](auto& impl)
            { impl.remove_one(where); }
        );
        return where;
    }

    void assign(size_type where, const void* ref)
    {
        return visit_impl(
            [where, ref](auto& impl)
            { return impl.assign_one(where, ref); }
        );
    }

    void assign(const_iterator where, const void* ref)
    {
        return assign(where.get_offset(), ref);
    }

    void reverse(size_type start, size_type n = -1)
    {
        return visit_impl(
            [start, n](auto& impl)
            { return impl.reverse(start, n); }
        );
    }

    [[nodiscard]]
    void* data_at(size_type idx) noexcept
    {
        return visit_impl(
            [idx](auto& impl)
            { return impl.data_at(idx); }
        );
    }

    [[nodiscard]]
    const void* data_at(size_type idx) const noexcept
    {
        return visit_impl(
            [idx](auto& impl)
            { return impl.data_at(idx); }
        );
    }

    /// @}

    /**
     * @name Visiting members
     */

    /// @{

    template <typename Visitor>
    decltype(auto) visit(Visitor&& vis, size_type start, size_type count)
    {
        if(start >= size())
            throw_out_of_range();
        count = std::min(size() - start, count);
        visit_script_type(
            std::forward<Visitor>(vis),
            element_type_id(),
            data_at(start),
            data_at(start + count)
        );
    }

    template <typename Visitor>
    decltype(auto) visit(Visitor&& vis, const_iterator start, const_iterator stop)
    {
        ASBIND20_ASSERT(this == start.get_container());
        ASBIND20_ASSERT(this == stop.get_container());

        visit_script_type(
            std::forward<Visitor>(vis),
            element_type_id(),
            data_at(start.get_offset()),
            data_at(stop.get_offset())
        );
    }

    /// @}

    /**
     * @brief Enumerate references for GC
     */
    void enum_refs()
    {
        return visit_impl(
            [](auto& impl)
            { return impl.enum_refs(); }
        );
    }
};
} // namespace asbind20::container

#ifdef _MSC_VER
#    pragma warning(pop)
#endif

#ifdef __GNUC__
#    pragma GCC diagnostic pop
#endif

#endif
