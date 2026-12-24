#ifndef SPECTATOR_POINTER_TRAITS
#define SPECTATOR_POINTER_TRAITS

#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"
#include "addressof.h"

// Answers questions about a pointer, or a class that behaves like a pointer.
//
// Such a class may give an answer itself, with a member type. If not, there is a
// default. This is how:
//
//     1. The general template has the default answer.
//     2. A second one is only valid if the class has the member type. The
//        compiler then prefers it, because it is more specific.

namespace spectator {

// Takes SomePointer<T, ...> apart, so that we can make SomePointer<U, ...>.
template<typename Pointer>
struct TakePointerApart { };

template<template<typename, typename...> class SomePointer, typename T, typename... Args>
struct TakePointerApart<SomePointer<T, Args...>> {
    typedef T FirstArgument;

    template<typename U>
    struct Replace {
        typedef SomePointer<U, Args...> type;
    };
};

// ---- What does it point to? ----

template<typename Pointer, typename = void>
struct ElementTypeOf {
    typedef typename TakePointerApart<Pointer>::FirstArgument type;
};

template<typename Pointer>
struct ElementTypeOf<Pointer, typename VoidType<typename Pointer::element_type>::type> {
    typedef typename Pointer::element_type type;
};

// ---- What type do you get when you subtract two of them? ----

template<typename Pointer, typename = void>
struct DifferenceTypeOfPointer {
    typedef ptrdiff_t type;
};

template<typename Pointer>
struct DifferenceTypeOfPointer<Pointer, typename VoidType<typename Pointer::difference_type>::type> {
    typedef typename Pointer::difference_type type;
};

// ---- What is the same kind of pointer, but to a U? ----

template<typename Pointer, typename U, typename = void>
struct RebindPointer {
    typedef typename TakePointerApart<Pointer>::template Replace<U>::type type;
};

template<typename Pointer, typename U>
struct RebindPointer<Pointer, U, typename VoidType<typename Pointer::template rebind<U>>::type> {
    typedef typename Pointer::template rebind<U> type;
};

// ---- All together ----

template<typename Pointer>
struct pointer_traits {
    typedef Pointer pointer;
    typedef typename ElementTypeOf<Pointer>::type element_type;
    typedef typename DifferenceTypeOfPointer<Pointer>::type difference_type;

    template<typename U>
    using rebind = typename RebindPointer<Pointer, U>::type;

    // Makes a pointer to an object. (For a pointer to void, nobody can call this.
    // But "void &" is an error, so we need some other type.)
    static pointer pointer_to(
        typename conditional<is_void<element_type>::value, char, element_type>::type &object)
    { return Pointer::pointer_to(object); }
};

// An ordinary pointer. This one is easy, because we know all the answers.
template<typename T>
struct pointer_traits<T *> {
    typedef T *pointer;
    typedef T element_type;
    typedef ptrdiff_t difference_type;

    template<typename U>
    using rebind = U *;

    static pointer pointer_to(
        typename conditional<is_void<T>::value, char, T>::type &object) noexcept
    { return spectator::addressof(object); }
};

} // close namespace spectator

#endif
