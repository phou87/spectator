#ifndef SPECTATOR_COMPOSITE_TYPES
#define SPECTATOR_COMPOSITE_TYPES

#include "logic.h"
#include "primary_types.h"

// Groups of the kinds in primary_types.h.

namespace spectator {

// Types you can do arithmetic with.
template<typename T>
struct is_arithmetic : public Or<is_integral<T>, is_floating_point<T>> { };

// Types that are built into the language.
template<typename T>
struct is_fundamental : public Or<is_arithmetic<T>, is_void<T>, IsNullPointer<T>> { };

// Types that are built out of other types.
template<typename T>
struct is_compound : public Not<is_fundamental<T>> { };

// Types that hold a single value.
template<typename T>
struct is_scalar : public Or<
    is_arithmetic<T>, is_enum<T>, is_pointer<T>, is_member_pointer<T>, IsNullPointer<T>
> { };

// Types you can make a variable of, and that take up memory.
template<typename T>
struct is_object : public Not<Or<is_function<T>, is_reference<T>, is_void<T>>> { };

} // close namespace spectator

#endif
