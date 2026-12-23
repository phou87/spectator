#ifndef SPECTATOR_SUPPORTED_OPERATIONS
#define SPECTATOR_SUPPORTED_OPERATIONS

#include "../basic_types.h"
#include "integral_constant.h"
#include "logic.h"
#include "primary_types.h"
#include "reference_modifiers.h"
#include "type_relationships.h"

// "What can I do with this type?"
//
// The three basic questions are: can I construct it, can I assign to it, and
// can I destroy it? Each one also comes in two stronger versions:
//
//   is_nothrow_...    Yes, and it promises never to throw an exception.
//   is_trivially_...  Yes, and it does so without running any code of its own.

namespace spectator {

// ---- Can I write T object(args...)? ----

template<typename T, typename... Args>
struct is_constructible
    : public integral_constant<bool, __is_constructible(T, Args...)> { };

template<typename T, typename... Args>
struct is_nothrow_constructible
    : public integral_constant<bool, __is_nothrow_constructible(T, Args...)> { };

template<typename T, typename... Args>
struct is_trivially_constructible
    : public integral_constant<bool, __is_trivially_constructible(T, Args...)> { };

// ---- ... with no arguments? ----

template<typename T>
struct is_default_constructible : public is_constructible<T> { };

template<typename T>
struct is_nothrow_default_constructible : public is_nothrow_constructible<T> { };

template<typename T>
struct is_trivially_default_constructible : public is_trivially_constructible<T> { };

// ---- ... from another T, by copying it? ----

template<typename T>
struct is_copy_constructible
    : public is_constructible<T, typename add_lvalue_reference<T const>::type> { };

template<typename T>
struct is_nothrow_copy_constructible
    : public is_nothrow_constructible<T, typename add_lvalue_reference<T const>::type> { };

template<typename T>
struct is_trivially_copy_constructible
    : public is_trivially_constructible<T, typename add_lvalue_reference<T const>::type> { };

// ---- ... from another T, by moving it? ----

template<typename T>
struct is_move_constructible
    : public is_constructible<T, typename add_rvalue_reference<T>::type> { };

template<typename T>
struct is_nothrow_move_constructible
    : public is_nothrow_constructible<T, typename add_rvalue_reference<T>::type> { };

template<typename T>
struct is_trivially_move_constructible
    : public is_trivially_constructible<T, typename add_rvalue_reference<T>::type> { };

// ---- Can I write a = b? ----

struct IsAssignableHelper {
    template<typename To, typename From, typename = decltype(declval<To>() = declval<From>())>
    static true_type test(int);

    template<typename To, typename From>
    static false_type test(...);
};

template<typename To, typename From>
struct is_assignable : public decltype(IsAssignableHelper::test<To, From>(0)) { };

// noexcept(expression) is true if the expression promises not to throw. We may
// only ask that about an expression that compiles, hence the extra step.
template<typename To, typename From, bool = is_assignable<To, From>::value>
struct IsNothrowAssignableHelper
    : public integral_constant<bool, noexcept(declval<To>() = declval<From>())> { };

template<typename To, typename From>
struct IsNothrowAssignableHelper<To, From, false> : public false_type { };

template<typename To, typename From>
struct is_nothrow_assignable : public IsNothrowAssignableHelper<To, From> { };

template<typename To, typename From>
struct is_trivially_assignable
    : public integral_constant<bool, __is_trivially_assignable(To, From)> { };

// ---- ... by copying? ----

template<typename T>
struct is_copy_assignable : public is_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_lvalue_reference<T const>::type
> { };

template<typename T>
struct is_nothrow_copy_assignable : public is_nothrow_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_lvalue_reference<T const>::type
> { };

template<typename T>
struct is_trivially_copy_assignable : public is_trivially_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_lvalue_reference<T const>::type
> { };

// ---- ... by moving? ----

template<typename T>
struct is_move_assignable : public is_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_rvalue_reference<T>::type
> { };

template<typename T>
struct is_nothrow_move_assignable : public is_nothrow_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_rvalue_reference<T>::type
> { };

template<typename T>
struct is_trivially_move_assignable : public is_trivially_assignable<
    typename add_lvalue_reference<T>::type,
    typename add_rvalue_reference<T>::type
> { };

// ---- Can I destroy it? ----

// Destroying an array destroys its elements, so ask about the element type.
template<typename T>
struct ElementOfArray {
    typedef T type;
};

template<typename T, size_t Size>
struct ElementOfArray<T[Size]> {
    typedef typename ElementOfArray<T>::type type;
};

struct IsDestructibleHelper {
    template<typename T, typename = decltype(declval<T &>().~T())>
    static true_type test(int);

    template<typename T>
    static false_type test(...);

    template<typename T, bool IsNothrow = noexcept(declval<T &>().~T())>
    static integral_constant<bool, IsNothrow> testNothrow(int);

    template<typename T>
    static false_type testNothrow(...);
};

template<typename T>
struct HasDestructor
    : public decltype(IsDestructibleHelper::test<typename ElementOfArray<T>::type>(0)) { };

template<typename T>
struct HasNothrowDestructor
    : public decltype(IsDestructibleHelper::testNothrow<typename ElementOfArray<T>::type>(0)) { };

template<typename T>
struct IsNeverDestructible : public integral_constant<bool,
    is_void<T>::value || is_function<T>::value ||
    (is_array<T>::value && is_same<T, typename ElementOfArray<T>::type>::value)
> { };

template<typename T>
struct is_destructible : public Or<
    is_reference<T>,
    And<Not<IsNeverDestructible<T>>, HasDestructor<T>>
> { };

template<typename T>
struct is_nothrow_destructible : public Or<
    is_reference<T>,
    And<Not<IsNeverDestructible<T>>, HasNothrowDestructor<T>>
> { };

// g++ and clang spell this question differently.
#ifdef __clang__
template<typename T>
struct is_trivially_destructible
    : public integral_constant<bool, __is_trivially_destructible(T)> { };
#else
template<typename T>
struct is_trivially_destructible : public integral_constant<
    bool, is_destructible<T>::value && __has_trivial_destructor(T)
> { };
#endif

} // close namespace spectator

#endif
