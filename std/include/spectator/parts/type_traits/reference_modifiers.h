#ifndef SPECTATOR_REFERENCE_MODIFIERS
#define SPECTATOR_REFERENCE_MODIFIERS

#include "logic.h"
#include "primary_types.h"

// Adding and removing references, plus declval.

namespace spectator {

template<typename T>
struct remove_reference {
    typedef T type;
};

template<typename T>
struct remove_reference<T &> {
    typedef T type;
};

template<typename T>
struct remove_reference<T &&> {
    typedef T type;
};

// Can "T &" exist? It cannot for void, or for types such as "void() const".
template<typename T, typename = void>
struct CanBeReferenced : public false_type { };

template<typename T>
struct CanBeReferenced<T, typename VoidType<T &>::type> : public true_type { };

// Adding && to a T& gives T&, not T&&. This is called "reference collapsing", and
// it is what makes forward() work.
template<typename T, bool = CanBeReferenced<T>::value>
struct AddReferenceHelper {
    typedef T &lvalue;
    typedef T &&rvalue;
};

template<typename T>
struct AddReferenceHelper<T, false> {
    typedef T lvalue;
    typedef T rvalue;
};

template<typename T>
struct add_lvalue_reference {
    typedef typename AddReferenceHelper<T>::lvalue type;
};

template<typename T>
struct add_rvalue_reference {
    typedef typename AddReferenceHelper<T>::rvalue type;
};

// Pretends to give you a T, without having to construct one. It has no body, so
// you can only use it where the code does not run, such as in decltype.
template<typename T>
typename add_rvalue_reference<T>::type declval() noexcept;

} // close namespace spectator

#endif
