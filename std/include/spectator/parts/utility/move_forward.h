#ifndef SPECTATOR_MOVE_FORWARD
#define SPECTATOR_MOVE_FORWARD

#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"
#include "../type_traits/reference_modifiers.h"
#include "../type_traits/supported_operations.h"

namespace spectator {

// move() does not move anything! It only turns an object into an rvalue reference
// (T &&), which says "I am done with this, so take its contents". That makes the
// compiler choose the move constructor or move assignment, and those do the
// moving.
template<typename T>
typename remove_reference<T>::type &&move(T &&arg) noexcept
{ return static_cast<typename remove_reference<T>::type &&>(arg); }

// A parameter has a name, so the compiler does not move from it by itself.
// forward() restores what the caller had: what they were done with can be moved,
// and what they still need cannot.
//
// Always write the type yourself: forward<Args>(args)...
template<typename T>
T &&forward(typename remove_reference<T>::type &arg) noexcept
{ return static_cast<T &&>(arg); }

template<typename T>
T &&forward(typename remove_reference<T>::type &&arg) noexcept
{
    static_assert(!is_lvalue_reference<T>::value, "cannot forward an rvalue as an lvalue");
    return static_cast<T &&>(arg);
}

// Moves only if moving cannot throw, and otherwise copies (if it can).
//
// A vector uses this to move its elements to a bigger block. If that fails
// halfway, the old block must still have all of its elements.
template<typename T>
typename conditional<
    !is_nothrow_move_constructible<T>::value && is_copy_constructible<T>::value,
    T const &,
    T &&
>::type
move_if_noexcept(T &arg) noexcept
{ return spectator::move(arg); }

} // close namespace spectator

#endif
