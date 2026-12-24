#ifndef SPECTATOR_INTEGRAL_CONSTANT
#define SPECTATOR_INTEGRAL_CONSTANT

namespace spectator {

// Wraps a value up as a type. Every yes/no question about a type inherits from
// true_type or false_type, which is why you write is_pointer<T>::value.
template<typename T, T v>
struct integral_constant {
    static constexpr T value = v;
    typedef T value_type;
    typedef integral_constant<T, v> type;
    constexpr operator T() const { return v; }
};

// C++11 also wants a definition outside the class, in case somebody takes its
// address.
template<typename T, T v>
constexpr T integral_constant<T, v>::value;

typedef integral_constant<bool, true> true_type;
typedef integral_constant<bool, false> false_type;

} // close namespace spectator

#endif
