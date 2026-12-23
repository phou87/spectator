#ifndef SPECTATOR_ADDRESSOF
#define SPECTATOR_ADDRESSOF

namespace spectator {

// The address of an object. That is normally just &object, but a class can
// overload the & operator to do something else. This always gets the address.
//
// The trick: treat the object as if it were a char. The & of a char cannot be
// overloaded. Then turn the result back into a pointer of the right type.
template<typename T>
T *addressof(T &object) noexcept
{
    return reinterpret_cast<T *>(
        &const_cast<char &>(reinterpret_cast<const volatile char &>(object)));
}

} // close namespace spectator

#endif
