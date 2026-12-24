#ifndef SPECTATOR_ADDRESSOF
#define SPECTATOR_ADDRESSOF

namespace spectator {

// The address of an object, even if its class overloads the & operator.
//
// The & of a char cannot be overloaded, so treat the object as a char for a
// moment.
template<typename T>
T *addressof(T &object) noexcept
{
    return reinterpret_cast<T *>(
        &const_cast<char &>(reinterpret_cast<const volatile char &>(object)));
}

} // close namespace spectator

#endif
