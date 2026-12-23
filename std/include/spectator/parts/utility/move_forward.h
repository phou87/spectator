#ifndef SPECTATOR_MOVE_FORWARD
#define SPECTATOR_MOVE_FORWARD

#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"
#include "../type_traits/reference_modifiers.h"
#include "../type_traits/supported_operations.h"

namespace spectator {

// move() does not move anything! It only says "I am done with this object, so
// feel free to take its contents". It does that by turning it into an rvalue
// reference (T &&), which makes the compiler choose the move constructor or
// move assignment. Those are what do the actual moving.
template<typename T>
typename remove_reference<T>::type &&move(T &&arg) noexcept
{ return static_cast<typename remove_reference<T>::type &&>(arg); }

// forward() passes an argument along exactly as it was given to us. Inside a
// function, a parameter always counts as an lvalue, because it has a name.
// forward() restores what the caller had: something they were done with stays
// movable, and something they still need stays safe.
//
// You always write the type yourself, as in forward<Args>(args)...
template<typename T>
T &&forward(typename remove_reference<T>::type &arg) noexcept
{ return static_cast<T &&>(arg); }

template<typename T>
T &&forward(typename remove_reference<T>::type &&arg) noexcept
{
    static_assert(!is_lvalue_reference<T>::value, "cannot forward an rvalue as an lvalue");
    return static_cast<T &&>(arg);
}

// Moves only if moving cannot throw; otherwise it copies (if it can).
//
// Think of vector moving its elements to a bigger block. If a move throws
// halfway, the elements that already moved are gone from the old block, and
// the vector is ruined. With copies, the old block is still intact.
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
