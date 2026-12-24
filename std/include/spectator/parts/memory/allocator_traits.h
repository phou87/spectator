#ifndef SPECTATOR_ALLOCATOR_TRAITS
#define SPECTATOR_ALLOCATOR_TRAITS

#include <new>
#include "../../limits"
#include "../type_traits/integral_constant.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"
#include "pointer_traits.h"

// An allocator only has to have value_type, allocate() and deallocate(). This
// fills in the rest, so containers always go through allocator_traits.

namespace spectator {

// ---- Member types: use the one in the allocator, or else a default ----
//
// See pointer_traits.h for how this works.

template<typename Alloc, typename = void>
struct PointerOf {
    typedef typename Alloc::value_type *type;
};

template<typename Alloc>
struct PointerOf<Alloc, typename VoidType<typename Alloc::pointer>::type> {
    typedef typename Alloc::pointer type;
};

template<typename Alloc, typename = void>
struct ConstPointerOf {
    typedef typename pointer_traits<typename PointerOf<Alloc>::type>
        ::template rebind<const typename Alloc::value_type> type;
};

template<typename Alloc>
struct ConstPointerOf<Alloc, typename VoidType<typename Alloc::const_pointer>::type> {
    typedef typename Alloc::const_pointer type;
};

template<typename Alloc, typename = void>
struct VoidPointerOf {
    typedef typename pointer_traits<typename PointerOf<Alloc>::type>::template rebind<void> type;
};

template<typename Alloc>
struct VoidPointerOf<Alloc, typename VoidType<typename Alloc::void_pointer>::type> {
    typedef typename Alloc::void_pointer type;
};

template<typename Alloc, typename = void>
struct ConstVoidPointerOf {
    typedef typename pointer_traits<typename PointerOf<Alloc>::type>
        ::template rebind<const void> type;
};

template<typename Alloc>
struct ConstVoidPointerOf<Alloc, typename VoidType<typename Alloc::const_void_pointer>::type> {
    typedef typename Alloc::const_void_pointer type;
};

template<typename Alloc, typename = void>
struct DifferenceTypeOf {
    typedef typename pointer_traits<typename PointerOf<Alloc>::type>::difference_type type;
};

template<typename Alloc>
struct DifferenceTypeOf<Alloc, typename VoidType<typename Alloc::difference_type>::type> {
    typedef typename Alloc::difference_type type;
};

template<typename Alloc, typename = void>
struct SizeTypeOf {
    typedef typename make_unsigned<typename DifferenceTypeOf<Alloc>::type>::type type;
};

template<typename Alloc>
struct SizeTypeOf<Alloc, typename VoidType<typename Alloc::size_type>::type> {
    typedef typename Alloc::size_type type;
};

// Should the allocator go along when a container is copied, moved or swapped? By
// default, it does not.

template<typename Alloc, typename = void>
struct PropagateOnCopy : public false_type { };

template<typename Alloc>
struct PropagateOnCopy<Alloc, typename VoidType<
    typename Alloc::propagate_on_container_copy_assignment>::type>
    : public Alloc::propagate_on_container_copy_assignment { };

template<typename Alloc, typename = void>
struct PropagateOnMove : public false_type { };

template<typename Alloc>
struct PropagateOnMove<Alloc, typename VoidType<
    typename Alloc::propagate_on_container_move_assignment>::type>
    : public Alloc::propagate_on_container_move_assignment { };

template<typename Alloc, typename = void>
struct PropagateOnSwap : public false_type { };

template<typename Alloc>
struct PropagateOnSwap<Alloc, typename VoidType<
    typename Alloc::propagate_on_container_swap>::type>
    : public Alloc::propagate_on_container_swap { };

// The same allocator, but for objects of type U. By default, SomeAllocator<T, ...>
// becomes SomeAllocator<U, ...>.

template<typename Alloc, typename U>
struct ReplaceFirstArgument { };

template<template<typename, typename...> class SomeAllocator,
         typename T, typename... Args, typename U>
struct ReplaceFirstArgument<SomeAllocator<T, Args...>, U> {
    typedef SomeAllocator<U, Args...> type;
};

template<typename Alloc, typename U, typename = void>
struct RebindAllocator : public ReplaceFirstArgument<Alloc, U> { };

template<typename Alloc, typename U>
struct RebindAllocator<Alloc, U, typename VoidType<
    typename Alloc::template rebind<U>::other>::type> {
    typedef typename Alloc::template rebind<U>::other type;
};

// ---- Member functions: use the one in the allocator, or else a default ----
//
// Each has two overloads. The first is skipped if the allocator does not have the
// function. If it does, both would work, but we pass 0, and the "int" of the
// first is a better match for that than the "long" of the second.

template<typename Alloc, typename Size, typename Hint>
auto allocateWithHint(int, Alloc &a, Size count, Hint hint)
-> decltype(a.allocate(count, hint))
{ return a.allocate(count, hint); }

template<typename Alloc, typename Size, typename Hint>
auto allocateWithHint(long, Alloc &a, Size count, Hint)
-> decltype(a.allocate(count))
{ return a.allocate(count); }

template<typename Alloc, typename T, typename... Args>
auto constructWith(int, Alloc &a, T *where, Args &&... args)
-> decltype(a.construct(where, spectator::forward<Args>(args)...))
{ a.construct(where, spectator::forward<Args>(args)...); }

template<typename Alloc, typename T, typename... Args>
void constructWith(long, Alloc &, T *where, Args &&... args)
{ ::new (static_cast<void *>(where)) T(spectator::forward<Args>(args)...); }

template<typename Alloc, typename T>
auto destroyWith(int, Alloc &a, T *object)
-> decltype(a.destroy(object))
{ a.destroy(object); }

template<typename Alloc, typename T>
void destroyWith(long, Alloc &, T *object)
{ object->~T(); }

template<typename Size, typename Alloc>
auto maxSizeOf(int, const Alloc &a)
-> decltype(static_cast<Size>(a.max_size()))
{ return a.max_size(); }

template<typename Size, typename Alloc>
Size maxSizeOf(long, const Alloc &)
{ return numeric_limits<Size>::max(); }

template<typename Alloc>
auto selectForCopy(int, const Alloc &a)
-> decltype(a.select_on_container_copy_construction())
{ return a.select_on_container_copy_construction(); }

template<typename Alloc>
Alloc selectForCopy(long, const Alloc &a)
{ return a; }

// ---- All together ----

template<typename Alloc>
struct allocator_traits {
    typedef Alloc allocator_type;
    typedef typename Alloc::value_type value_type;

    typedef typename PointerOf<Alloc>::type pointer;
    typedef typename ConstPointerOf<Alloc>::type const_pointer;
    typedef typename VoidPointerOf<Alloc>::type void_pointer;
    typedef typename ConstVoidPointerOf<Alloc>::type const_void_pointer;
    typedef typename DifferenceTypeOf<Alloc>::type difference_type;
    typedef typename SizeTypeOf<Alloc>::type size_type;

    typedef integral_constant<bool, PropagateOnCopy<Alloc>::value>
        propagate_on_container_copy_assignment;
    typedef integral_constant<bool, PropagateOnMove<Alloc>::value>
        propagate_on_container_move_assignment;
    typedef integral_constant<bool, PropagateOnSwap<Alloc>::value>
        propagate_on_container_swap;

    template<typename U>
    using rebind_alloc = typename RebindAllocator<Alloc, U>::type;

    template<typename U>
    using rebind_traits = allocator_traits<rebind_alloc<U>>;

    static pointer allocate(Alloc &a, size_type count)
    { return a.allocate(count); }

    static pointer allocate(Alloc &a, size_type count, const_void_pointer hint)
    { return allocateWithHint(0, a, count, hint); }

    static void deallocate(Alloc &a, pointer memory, size_type count)
    { a.deallocate(memory, count); }

    template<typename T, typename... Args>
    static void construct(Alloc &a, T *where, Args &&... args)
    { constructWith(0, a, where, spectator::forward<Args>(args)...); }

    template<typename T>
    static void destroy(Alloc &a, T *object)
    { destroyWith(0, a, object); }

    static size_type max_size(const Alloc &a)
    { return maxSizeOf<size_type>(0, a); }

    // The allocator for a copy of a container.
    static Alloc select_on_container_copy_construction(const Alloc &a)
    { return selectForCopy(0, a); }
};

// ---- Helpers for containers ----

// ---- Helpers for containers ----
//
// These replace the allocator, but only if the last argument is a true_type. An
// allocator that is never assigned does not need to have an operator=.

template<typename Alloc>
void copyAllocator(Alloc &to, const Alloc &from, true_type)
{ to = from; }

template<typename Alloc>
void copyAllocator(Alloc &, const Alloc &, false_type) { }

template<typename Alloc>
void moveAllocator(Alloc &to, Alloc &from, true_type)
{ to = spectator::move(from); }

template<typename Alloc>
void moveAllocator(Alloc &, Alloc &, false_type) { }

template<typename Alloc>
void swapAllocators(Alloc &a, Alloc &b, true_type)
{ swap(a, b); }

template<typename Alloc>
void swapAllocators(Alloc &, Alloc &, false_type) { }

} // close namespace spectator

#endif
