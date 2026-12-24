#ifndef SPECTATOR_SWAP
#define SPECTATOR_SWAP

#include "../basic_types.h"
#include "move_forward.h"

namespace spectator {

// Exchanges two values. This is quick even for a big vector, because moving one
// only copies a few pointers.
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

// We write "swap(a, b)" and not "spectator::swap(a, b)", so that the compiler also
// finds a special version of swap that comes with the type of a and b.

} // close namespace spectator

#endif
