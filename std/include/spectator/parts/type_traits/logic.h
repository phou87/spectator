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
// Why is that useful? When the compiler tries out a function template and one
// of the types in its signature does not exist, that is not an error. The
// compiler just ignores that function and looks at the other overloads. (The
// rule is called SFINAE: Substitution Failure Is Not An Error.) So enable_if
// in a signature means "this function only exists when the condition holds".
template<bool Condition, typename T = void>
struct enable_if { };

template<typename T>
struct enable_if<true, T> {
    typedef T type;
};

// The helpers below are not in the standard.
//
// They are &&, || and ! for traits. Like the real && and ||, they stop at the
// first answer: Or<A, B> never looks inside B if A is already true. That
// matters when looking inside B would not even compile.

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

// VoidType<Anything>::type is void, provided that Anything is a valid type.
// We use it to ask "does this type have a member type called X?". See
// parts/memory/pointer_traits.h for an example.
template<typename...>
struct VoidType {
    typedef void type;
};

} // close namespace spectator

#endif
