#ifndef SPECTATOR_TYPE_PROPERTIES
#define SPECTATOR_TYPE_PROPERTIES

#include "../basic_types.h"
#include "composite_types.h"
#include "integral_constant.h"
#include "logic.h"

// "What is this type like?"
//
// Many of these depend on details of a class that code cannot look at from the
// outside, such as whether it has a virtual function. Only the compiler knows,
// so we ask it with one of its built-in __questions.

namespace spectator {

// is_const is in primary_types.h, because is_function needs it.

template<typename T>
struct is_volatile : public false_type { };

template<typename T>
struct is_volatile<T volatile> : public true_type { };

// Is it safe to copy this type byte by byte, for example with memcpy?
template<typename T>
struct is_trivially_copyable : public integral_constant<bool, __is_trivially_copyable(T)> { };

// The same, and it can also be created without running any code.
template<typename T>
struct is_trivial : public integral_constant<bool, __is_trivial(T)> { };

// Is it laid out in memory the way a C struct would be?
template<typename T>
struct is_standard_layout : public integral_constant<bool, __is_standard_layout(T)> { };

// "Plain Old Data": a type that C would understand.
template<typename T>
struct is_pod : public integral_constant<
    bool, is_trivial<T>::value && is_standard_layout<T>::value
> { };

// Can it be used in a constexpr?
template<typename T>
struct is_literal_type : public integral_constant<bool, __is_literal_type(T)> { };

// Is it a class with no data in it?
template<typename T>
struct is_empty : public integral_constant<bool, __is_empty(T)> { };

// Does it have at least one virtual function?
template<typename T>
struct is_polymorphic : public integral_constant<bool, __is_polymorphic(T)> { };

// Does it have a pure virtual function (= 0), so that you cannot create one?
template<typename T>
struct is_abstract : public integral_constant<bool, __is_abstract(T)> { };

template<typename T>
struct has_virtual_destructor : public integral_constant<bool, __has_virtual_destructor(T)> { };

// Can it be negative? We check whether -1 really is less than 0. In an
// unsigned type, -1 wraps around to a huge positive number.
template<typename T, bool = is_arithmetic<T>::value>
struct IsSignedHelper : public integral_constant<bool, T(-1) < T(0)> { };

template<typename T>
struct IsSignedHelper<T, false> : public false_type { };

template<typename T>
struct is_signed : public IsSignedHelper<T> { };

template<typename T>
struct is_unsigned : public integral_constant<
    bool, is_arithmetic<T>::value && !is_signed<T>::value
> { };

// How strictly must it be lined up in memory? An alignment of 8 means that its
// address must be a multiple of 8.
template<typename T>
struct alignment_of : public integral_constant<size_t, alignof(T)> { };

// How many dimensions does this array have? int[3][4] has 2.
template<typename T>
struct rank : public integral_constant<size_t, 0> { };

template<typename T, size_t Size>
struct rank<T[Size]> : public integral_constant<size_t, 1 + rank<T>::value> { };

template<typename T>
struct rank<T[]> : public integral_constant<size_t, 1 + rank<T>::value> { };

// How big is dimension number N? extent<int[3][4], 1> is 4.
template<typename T, unsigned N = 0>
struct extent : public integral_constant<size_t, 0> { };

template<typename T, size_t Size>
struct extent<T[Size], 0> : public integral_constant<size_t, Size> { };

template<typename T, size_t Size, unsigned N>
struct extent<T[Size], N> : public extent<T, N - 1> { };

template<typename T>
struct extent<T[], 0> : public integral_constant<size_t, 0> { };

template<typename T, unsigned N>
struct extent<T[], N> : public extent<T, N - 1> { };

} // close namespace spectator

#endif
