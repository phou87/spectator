#ifndef SPECTATOR_KEY_OF_VALUE
#define SPECTATOR_KEY_OF_VALUE

#include "../utility/pair.h"

namespace spectator {

// Sets and maps work the same inside, except for what the key is: the element
// itself, or only the first half of the pair. These two say how to get it.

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
