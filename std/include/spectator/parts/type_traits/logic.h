#ifndef SPECTATOR_LOGIC
#define SPECTATOR_LOGIC

#include "integral_constant.h"

// Making decisions with types, at compile time.

namespace spectator {

// An "if/else" that picks a type: conditional<true, A, B>::type is A.
template<bool Condition, typename First, typename Second>
struct conditional {
    typedef First type;
};

template<typename First, typename Second>
struct conditional<false, First, Second> {
    typedef Second type;
};

// enable_if<true, T>::type is T, but enable_if<false, T>::type does not exist.
//
// If the declaration of a function template uses a type that does not exist, then
// the compiler just ignores that function. (This is called SFINAE: Substitution
// Failure Is Not An Error.) So enable_if means "this function only exists when the
// condition holds".
template<bool Condition, typename T = void>
struct enable_if { };

template<typename T>
struct enable_if<true, T> {
    typedef T type;
};

// The helpers below are not in the standard.
//
// These are &&, || and ! for traits. Or<A, B> never looks inside B if A is true,
// because that might not compile.

template<typename...>
struct Or : public false_type { };

template<typename First, typename... Rest>
struct Or<First, Rest...> : public conditional<First::value, true_type, Or<Rest...>>::type { };

template<typename...>
struct And : public true_type { };

template<typename First, typename... Rest>
struct And<First, Rest...> : public conditional<First::value, And<Rest...>, false_type>::type { };

template<typename Trait>
struct Not : public integral_constant<bool, !Trait::value> { };

// VoidType<Anything>::type is void, if Anything is a valid type. We use it to ask
// whether a type has a certain member. See pointer_traits.h for an example.
template<typename...>
struct VoidType {
    typedef void type;
};

} // close namespace spectator

#endif
