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

// Is "T &" a type that is allowed to exist? The answer is no for void, and for
// member function types such as "void() const".
template<typename T, typename = void>
struct CanBeReferenced : public false_type { };

template<typename T>
struct CanBeReferenced<T, typename VoidType<T &>::type> : public true_type { };

// Adding && to something that is already a T& gives T&, not T&&. The language
// calls this "reference collapsing", and it is what makes forward() work.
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

// Pretends to give you a T, without needing to know how to construct one. It
// has no body, so it can never be called. It is only for use inside decltype,
// sizeof and noexcept, which look at an expression without running it.
template<typename T>
typename add_rvalue_reference<T>::type declval() noexcept;

} // close namespace spectator

#endif
