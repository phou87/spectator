#ifndef SPECTATOR_SWAP
#define SPECTATOR_SWAP

#include "../basic_types.h"
#include "move_forward.h"

namespace spectator {

// Exchanges two values. Moving instead of copying makes this cheap even for
// big objects: three moves of a vector only shuffle some pointers around.
template<typename T>
void swap(T &a, T &b)
noexcept(is_nothrow_move_constructible<T>::value && is_nothrow_move_assignable<T>::value)
{
    T temporary = spectator::move(a);
    a = spectator::move(b);
    b = spectator::move(temporary);
}

// Exchanges two arrays, element by element.
template<typename T, size_t Size>
void swap(T (&a)[Size], T (&b)[Size]) noexcept(noexcept(swap(*a, *b)))
{
    for (size_t i = 0; i < Size; ++i)
        swap(a[i], b[i]);
}

// A note on calling swap. In this library you will see plain "swap(a, b)", not
// "spectator::swap(a, b)". That lets the compiler also find a special version
// of swap that lives next to the type of a and b. In most other places we do
// write "spectator::" in front, to be sure that we get our own function.

} // close namespace spectator

#endif
