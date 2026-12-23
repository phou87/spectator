#ifndef SPECTATOR_TYPE_RELATIONSHIPS
#define SPECTATOR_TYPE_RELATIONSHIPS

#include "integral_constant.h"
#include "primary_types.h"
#include "reference_modifiers.h"

// Questions about two types.

namespace spectator {

// Are these the very same type?
template<typename T, typename U>
struct is_same : public false_type { };

template<typename T>
struct is_same<T, T> : public true_type { };

// Is Derived a class that inherits from Base (or the same class)?
template<typename Base, typename Derived>
struct is_base_of : public integral_constant<bool, __is_base_of(Base, Derived)> { };

// Could you pass a From to a function that takes a To?
//
// We find out by pretending to do exactly that. If the call to take<To>() does
// not compile, the first overload of test() drops out and we get false_type.
struct IsConvertibleHelper {
    template<typename To>
    static void take(To);

    template<typename From, typename To, typename = decltype(take<To>(declval<From>()))>
    static true_type test(int);

    template<typename From, typename To>
    static false_type test(...);
};

// You cannot pass a void, a function or an array by value, so those need their
// own rule: the only such conversion that works is from void to void.
template<typename From, typename To, bool =
    is_void<From>::value || is_function<To>::value || is_array<To>::value>
struct IsConvertibleSelector : public is_void<To> { };

template<typename From, typename To>
struct IsConvertibleSelector<From, To, false>
    : public decltype(IsConvertibleHelper::test<From, To>(0)) { };

template<typename From>
struct IsConvertibleSelector<From, void, false> : public false_type { };

template<typename From, typename To>
struct is_convertible : public IsConvertibleSelector<From, To> { };

} // close namespace spectator

#endif
