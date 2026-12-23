#ifndef SPECTATOR_PRIMARY_TYPES
#define SPECTATOR_PRIMARY_TYPES

#include "../basic_types.h"
#include "const_volatile_qualifications.h"
#include "integral_constant.h"
#include "logic.h"

// "What kind of type is this?"
//
// Every type in C++ belongs to exactly one of the kinds in this file, so for
// any T exactly one of these traits is true.

namespace spectator {

// ---- void ----

template<typename T>
struct IsVoidHelper : public false_type { };

template<>
struct IsVoidHelper<void> : public true_type { };

// "const void" is a kind of void too, so we strip const and volatile first.
template<typename T>
struct is_void : public IsVoidHelper<typename remove_cv<T>::type> { };

// ---- The type of nullptr (C++14 made this one standard) ----

template<typename T>
struct IsNullPointerHelper : public false_type { };

template<>
struct IsNullPointerHelper<nullptr_t> : public true_type { };

template<typename T>
struct IsNullPointer : public IsNullPointerHelper<typename remove_cv<T>::type> { };

// ---- Whole numbers. There is no trick here, just a list. ----

template<typename T> struct IsIntegralHelper : public false_type { };

template<> struct IsIntegralHelper<bool>               : public true_type { };
template<> struct IsIntegralHelper<char>               : public true_type { };
template<> struct IsIntegralHelper<signed char>        : public true_type { };
template<> struct IsIntegralHelper<unsigned char>      : public true_type { };
template<> struct IsIntegralHelper<wchar_t>            : public true_type { };
template<> struct IsIntegralHelper<char16_t>           : public true_type { };
template<> struct IsIntegralHelper<char32_t>           : public true_type { };
template<> struct IsIntegralHelper<short>              : public true_type { };
template<> struct IsIntegralHelper<unsigned short>     : public true_type { };
template<> struct IsIntegralHelper<int>                : public true_type { };
template<> struct IsIntegralHelper<unsigned int>       : public true_type { };
template<> struct IsIntegralHelper<long>               : public true_type { };
template<> struct IsIntegralHelper<unsigned long>      : public true_type { };
template<> struct IsIntegralHelper<long long>          : public true_type { };
template<> struct IsIntegralHelper<unsigned long long> : public true_type { };

template<typename T>
struct is_integral : public IsIntegralHelper<typename remove_cv<T>::type> { };

// ---- Numbers with a decimal point ----

template<typename T> struct IsFloatingPointHelper : public false_type { };

template<> struct IsFloatingPointHelper<float>       : public true_type { };
template<> struct IsFloatingPointHelper<double>      : public true_type { };
template<> struct IsFloatingPointHelper<long double> : public true_type { };

template<typename T>
struct is_floating_point : public IsFloatingPointHelper<typename remove_cv<T>::type> { };

// ---- Arrays, both with a known size and without ----

template<typename T>
struct is_array : public false_type { };

template<typename T, size_t Size>
struct is_array<T[Size]> : public true_type { };

template<typename T>
struct is_array<T[]> : public true_type { };

// ---- Pointers ----

template<typename T>
struct IsPointerHelper : public false_type { };

template<typename T>
struct IsPointerHelper<T *> : public true_type { };

template<typename T>
struct is_pointer : public IsPointerHelper<typename remove_cv<T>::type> { };

// ---- References ----

template<typename T>
struct is_lvalue_reference : public false_type { };

template<typename T>
struct is_lvalue_reference<T &> : public true_type { };

template<typename T>
struct is_rvalue_reference : public false_type { };

template<typename T>
struct is_rvalue_reference<T &&> : public true_type { };

template<typename T>
struct is_reference : public Or<is_lvalue_reference<T>, is_rvalue_reference<T>> { };

// ---- Functions ----

template<typename T>
struct is_const : public false_type { };

template<typename T>
struct is_const<T const> : public true_type { };

// If you add const to a type, it becomes const... unless the type is a
// function or a reference, where the compiler drops the const again. So: if
// it refuses to become const and it is not a reference, it is a function.
template<typename T>
struct is_function : public integral_constant<
    bool, !is_const<T const>::value && !is_reference<T>::value
> { };

// ---- Pointers to a member of a class, such as &Person::name ----

template<typename T>
struct IsMemberPointerHelper : public false_type { };

template<typename T, typename Class>
struct IsMemberPointerHelper<T Class::*> : public true_type { };

template<typename T>
struct is_member_pointer : public IsMemberPointerHelper<typename remove_cv<T>::type> { };

template<typename T>
struct IsMemberFunctionPointerHelper : public false_type { };

template<typename T, typename Class>
struct IsMemberFunctionPointerHelper<T Class::*> : public is_function<T> { };

template<typename T>
struct is_member_function_pointer
    : public IsMemberFunctionPointerHelper<typename remove_cv<T>::type> { };

template<typename T>
struct is_member_object_pointer : public integral_constant<
    bool, is_member_pointer<T>::value && !is_member_function_pointer<T>::value
> { };

// ---- Classes, unions and enums ----

// Inside the language a union looks just like a class, so only the compiler
// can tell them apart. Names that start with two underscores, like this one,
// are questions that the compiler answers for us. g++ and clang both have it.
template<typename T>
struct is_union : public integral_constant<bool, __is_union(T)> { };

// Only classes and unions can have members. So we try to write down the type
// "pointer to a member of T". If that is not a valid type, then the first
// overload drops out and the second one, which accepts anything, is chosen.
struct IsClassOrUnionHelper {
    template<typename T>
    static true_type test(int T::*);

    template<typename T>
    static false_type test(...);
};

template<typename T>
struct IsClassOrUnion : public decltype(IsClassOrUnionHelper::test<T>(nullptr)) { };

template<typename T>
struct is_class : public integral_constant<
    bool, IsClassOrUnion<T>::value && !is_union<T>::value
> { };

// An enum is whatever is left once we have ruled out everything else.
template<typename T>
struct is_enum : public integral_constant<bool,
    !is_void<T>::value           &&
    !IsNullPointer<T>::value     &&
    !is_integral<T>::value       &&
    !is_floating_point<T>::value &&
    !is_array<T>::value          &&
    !is_pointer<T>::value        &&
    !is_reference<T>::value      &&
    !is_function<T>::value       &&
    !is_member_pointer<T>::value &&
    !IsClassOrUnion<T>::value
> { };

} // close namespace spectator

#endif
