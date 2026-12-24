#ifndef SPECTATOR_HASH
#define SPECTATOR_HASH

#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"

namespace spectator {

// Turns a value into a number, for unordered_map and unordered_set.
//
// Equal values must give equal numbers. Different values should give different
// numbers as much as possible, but do not have to.
//
// To use your own class as a key, write a specialization of hash for it.
template<typename T>
struct hash;

inline size_t hashBytes(const void *data, size_t length) noexcept
{
    const unsigned char *bytes = static_cast<const unsigned char *>(data);
    size_t result = 0;
    for (size_t i = 0; i < length; ++i)
        result = 31 * result + bytes[i];
    return result;
}

// ---- Built-in types ----

// A whole number is already a number.
template<typename T>
struct HashOfInteger {
    typedef T argument_type;
    typedef size_t result_type;
    size_t operator()(T value) const noexcept { return static_cast<size_t>(value); }
};

template<> struct hash<bool>               : public HashOfInteger<bool> { };
template<> struct hash<char>               : public HashOfInteger<char> { };
template<> struct hash<signed char>        : public HashOfInteger<signed char> { };
template<> struct hash<unsigned char>      : public HashOfInteger<unsigned char> { };
template<> struct hash<wchar_t>            : public HashOfInteger<wchar_t> { };
template<> struct hash<char16_t>           : public HashOfInteger<char16_t> { };
template<> struct hash<char32_t>           : public HashOfInteger<char32_t> { };
template<> struct hash<short>              : public HashOfInteger<short> { };
template<> struct hash<unsigned short>     : public HashOfInteger<unsigned short> { };
template<> struct hash<int>                : public HashOfInteger<int> { };
template<> struct hash<unsigned int>       : public HashOfInteger<unsigned int> { };
template<> struct hash<long>               : public HashOfInteger<long> { };
template<> struct hash<unsigned long>      : public HashOfInteger<unsigned long> { };
template<> struct hash<long long>          : public HashOfInteger<long long> { };
template<> struct hash<unsigned long long> : public HashOfInteger<unsigned long long> { };

// 0.0 and -0.0 are equal, but their bytes differ.
template<>
struct hash<float> {
    typedef float argument_type;
    typedef size_t result_type;
    size_t operator()(float value) const noexcept
    { return value == 0 ? 0 : hashBytes(&value, sizeof(value)); }
};

template<>
struct hash<double> {
    typedef double argument_type;
    typedef size_t result_type;
    size_t operator()(double value) const noexcept
    { return value == 0 ? 0 : hashBytes(&value, sizeof(value)); }
};

// A long double can have unused bytes that contain anything. A double has none.
template<>
struct hash<long double> {
    typedef long double argument_type;
    typedef size_t result_type;
    size_t operator()(long double value) const noexcept
    { return hash<double>()(static_cast<double>(value)); }
};

template<typename T>
struct hash<T *> {
    typedef T *argument_type;
    typedef size_t result_type;
    size_t operator()(T *pointer) const noexcept
    { return reinterpret_cast<size_t>(pointer); }
};

} // close namespace spectator

#endif
