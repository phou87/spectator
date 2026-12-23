#ifndef SPECTATOR_KEY_OF_VALUE
#define SPECTATOR_KEY_OF_VALUE

#include "../utility/pair.h"

namespace spectator {

// A set and a map work the same inside. The one difference is what they look
// at to find an element: a set uses the element itself, but in a map each
// element is a pair, and only the first half of it is the key.
//
// So we write the inside of those containers just once, and pass it one of
// these two classes to say how to get the key.

template<typename T>
struct KeyIsWholeValue {
    typedef T Key;
    static const Key &get(const T &value) { return value; }
};

template<typename First, typename Second>
struct KeyIsFirstOfPair {
    typedef First Key;
    static const Key &get(const pair<const First, Second> &value) { return value.first; }
};

} // close namespace spectator

#endif
