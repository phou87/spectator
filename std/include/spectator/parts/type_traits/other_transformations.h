#ifndef SPECTATOR_OTHER_TRANSFORMATIONS
#define SPECTATOR_OTHER_TRANSFORMATIONS

#include "../basic_types.h"
#include "const_volatile_qualifications.h"
#include "logic.h"
#include "primary_types.h"
#include "reference_modifiers.h"
#include "type_relationships.h"

// Traits that turn one type into another.

namespace spectator {

// ---- Pointers ----

// We look at the type without its const, so that "int *const" also matches.
template<typename T, typename WithoutCv>
struct RemovePointerSelector {
    typedef T type;
};

template<typename T, typename U>
struct RemovePointerSelector<T, U *> {
    typedef U type;
};

template<typename T>
struct remove_pointer : public RemovePointerSelector<T, typename remove_cv<T>::type> { };

// A pointer to a reference does not exist, so we remove the reference first.
// There are also no pointers to member function types such as "void() const".
// Those stay the way they are.
template<typename T, typename = void>
struct AddPointerHelper {
    typedef T type;
};

template<typename T>
struct AddPointerHelper<T, typename VoidType<typename remove_reference<T>::type *>::type> {
    typedef typename remove_reference<T>::type *type;
};

template<typename T>
struct add_pointer : public AddPointerHelper<T> { };

// ---- Arrays ----

// int[3][4] becomes int[4].
template<typename T>
struct remove_extent {
    typedef T type;
};

template<typename T, size_t Size>
struct remove_extent<T[Size]> {
    typedef T type;
};

template<typename T>
struct remove_extent<T[]> {
    typedef T type;
};

// int[3][4] becomes int.
template<typename T>
struct remove_all_extents {
    typedef T type;
};

template<typename T, size_t Size>
struct remove_all_extents<T[Size]> {
    typedef typename remove_all_extents<T>::type type;
};

template<typename T>
struct remove_all_extents<T[]> {
    typedef typename remove_all_extents<T>::type type;
};

// ---- Signed and unsigned ----

// Copies the const and volatile of From onto To.
template<typename From, typename To>
struct CopyCv {
    typedef To type;
};

template<typename From, typename To>
struct CopyCv<From const, To> {
    typedef To const type;
};

template<typename From, typename To>
struct CopyCv<From volatile, To> {
    typedef To volatile type;
};

template<typename From, typename To>
struct CopyCv<From const volatile, To> {
    typedef To const volatile type;
};

// Finds the whole number type that has a given size.
template<size_t Size>
struct IntegerOfSize {
    typedef typename conditional<Size == sizeof(signed char), signed char,
            typename conditional<Size == sizeof(short), short,
            typename conditional<Size == sizeof(int), int,
            typename conditional<Size == sizeof(long), long,
            long long>::type>::type>::type>::type type;
};

// Enums, wchar_t, char16_t and char32_t have no signed or unsigned partner of
// their own, so the general case picks an ordinary integer of the same size.
template<typename T>
struct MakeSignedHelper {
    typedef typename IntegerOfSize<sizeof(T)>::type type;
};

template<> struct MakeSignedHelper<char>               { typedef signed char type; };
template<> struct MakeSignedHelper<signed char>        { typedef signed char type; };
template<> struct MakeSignedHelper<unsigned char>      { typedef signed char type; };
template<> struct MakeSignedHelper<short>              { typedef short type; };
template<> struct MakeSignedHelper<unsigned short>     { typedef short type; };
template<> struct MakeSignedHelper<int>                { typedef int type; };
template<> struct MakeSignedHelper<unsigned int>       { typedef int type; };
template<> struct MakeSignedHelper<long>               { typedef long type; };
template<> struct MakeSignedHelper<unsigned long>      { typedef long type; };
template<> struct MakeSignedHelper<long long>          { typedef long long type; };
template<> struct MakeSignedHelper<unsigned long long> { typedef long long type; };

template<typename T> struct MakeUnsignedHelper;
template<> struct MakeUnsignedHelper<signed char> { typedef unsigned char type; };
template<> struct MakeUnsignedHelper<short>       { typedef unsigned short type; };
template<> struct MakeUnsignedHelper<int>         { typedef unsigned int type; };
template<> struct MakeUnsignedHelper<long>        { typedef unsigned long type; };
template<> struct MakeUnsignedHelper<long long>   { typedef unsigned long long type; };

template<typename T>
struct make_signed {
    static_assert(is_integral<T>::value || is_enum<T>::value,
        "make_signed only works on whole numbers and enums");
    static_assert(!is_same<typename remove_cv<T>::type, bool>::value,
        "make_signed does not work on bool");

    typedef typename CopyCv<
        T, typename MakeSignedHelper<typename remove_cv<T>::type>::type
    >::type type;
};

// First find the signed type, then its unsigned partner.
template<typename T>
struct make_unsigned {
    typedef typename CopyCv<
        T,
        typename MakeUnsignedHelper<
            typename make_signed<typename remove_cv<T>::type>::type
        >::type
    >::type type;
};

// ---- Everything else ----

// What happens to a type when you pass it to a function by value: references
// and const disappear, and arrays and functions turn into pointers.
template<typename T>
struct decay {
private:
    typedef typename remove_reference<T>::type U;

public:
    typedef typename conditional<
        is_array<U>::value,
        typename add_pointer<typename remove_extent<U>::type>::type,
        typename conditional<
            is_function<U>::value,
            typename add_pointer<U>::type,
            typename remove_cv<U>::type
        >::type
    >::type type;
};

// A type that all of the given types can be converted to. For two types, we
// let the ?: operator work it out, since it has the same problem to solve.
template<typename... Types>
struct common_type;

template<typename T>
struct common_type<T> {
    typedef typename decay<T>::type type;
};

template<typename T, typename U>
struct common_type<T, U> {
    typedef typename decay<decltype(true ? declval<T>() : declval<U>())>::type type;
};

template<typename T, typename U, typename... Rest>
struct common_type<T, U, Rest...> {
    typedef typename common_type<typename common_type<T, U>::type, Rest...>::type type;
};

// The integer type that an enum is stored as.
template<typename T>
struct underlying_type {
    typedef __underlying_type(T) type;
};

// The strictest alignment that any built-in type needs.
union MostAligned {
    long long wholeNumber;
    long double decimalNumber;
    void *pointer;
};

// A block of raw memory that is big enough, and lined up well enough, to build
// an object of the given size in later.
template<size_t Size, size_t Alignment = alignof(MostAligned)>
struct aligned_storage {
    struct type {
        alignas(Alignment) unsigned char bytes[Size];
    };
};

// The largest of some numbers.
template<size_t First, size_t... Rest>
struct LargestOf;

template<size_t Only>
struct LargestOf<Only> : public integral_constant<size_t, Only> { };

template<size_t First, size_t Second, size_t... Rest>
struct LargestOf<First, Second, Rest...>
    : public LargestOf<(First > Second ? First : Second), Rest...> { };

// The same as aligned_storage, but with room for any one of the given types.
template<size_t Size, typename... Types>
struct aligned_union {
    static constexpr size_t alignment_value = LargestOf<alignof(Types)...>::value;

    typedef typename aligned_storage<
        LargestOf<Size, sizeof(Types)...>::value, alignment_value
    >::type type;
};

template<size_t Size, typename... Types>
constexpr size_t aligned_union<Size, Types...>::alignment_value;

} // close namespace spectator

#endif
