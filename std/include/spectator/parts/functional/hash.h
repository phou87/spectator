#ifndef SPECTATOR_HASH
#define SPECTATOR_HASH

#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"

namespace spectator {

// Turns a value into a number, for use in unordered_map and unordered_set.
//
// There is only one rule: equal values must give equal numbers. Different
// values should give different numbers as much as possible, but do not have to.
//
// To use your own class as a key, write a specialization of hash for it.
template<typename T>
struct hash;

// ---- Turning a series of bytes into one number ----

// This method is called FNV-1a. The multiplication spreads the effect of each
// byte over the entire number. The two constants were chosen by its inventors,
// because they turned out to give few collisions.
inline size_t hashBytes(const void *data, size_t length) noexcept
{
    const unsigned char *bytes = static_cast<const unsigned char *>(data);
    unsigned long long result = 14695981039346656037ULL;
    for (size_t i = 0; i < length; ++i) {
        result ^= bytes[i];
        result *= 1099511628211ULL;
    }
    return static_cast<size_t>(result);
}

// Mixes another hash into the one that you have so far.
inline size_t combineHashes(size_t soFar, size_t next) noexcept
{ return soFar * 31 + next; }

// ---- Built-in types ----

// A whole number is already a number, so there is nothing to do.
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

// Zero needs special care. 0.0 and -0.0 are equal, but their bytes differ.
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

// Some of the bytes of a long double are often unused, and can contain
// anything. A double has no such gaps, so we use that. It is less precise, so
// some values that are nearly the same will get the same hash, but that's OK.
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
