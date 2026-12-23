#ifndef SPECTATOR_CONST_VOLATILE_QUALIFICATIONS
#define SPECTATOR_CONST_VOLATILE_QUALIFICATIONS

// Adding and removing const and volatile. ("cv" is short for the two together.)
//
// The "remove" traits show the most common trick in this library. There is a
// general template that leaves the type alone, and a more specific one that
// matches only "something const". The compiler always picks the most specific
// match, and that one gives back the "something" without the const.

namespace spectator {

template<typename T>
struct remove_const {
    typedef T type;
};

template<typename T>
struct remove_const<T const> {
    typedef T type;
};

template<typename T>
struct remove_volatile {
    typedef T type;
};

template<typename T>
struct remove_volatile<T volatile> {
    typedef T type;
};

template<typename T>
struct remove_cv {
    typedef typename remove_const<typename remove_volatile<T>::type>::type type;
};

template<typename T>
struct add_const {
    typedef T const type;
};

template<typename T>
struct add_volatile {
    typedef T volatile type;
};

template<typename T>
struct add_cv {
    typedef typename add_const<typename add_volatile<T>::type>::type type;
};

} // close namespace spectator

#endif
