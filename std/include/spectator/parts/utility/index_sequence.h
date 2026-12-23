#ifndef SPECTATOR_INDEX_SEQUENCE
#define SPECTATOR_INDEX_SEQUENCE

#include "../basic_types.h"

namespace spectator {

// A list of numbers that exists only at compile time. (C++14 added this to the
// standard as std::index_sequence.)
//
// It is how we loop over a tuple. If Is is the list 0, 1, 2 then this:
//
//     f(get<Is>(t)...)
//
// is expanded by the compiler into this:
//
//     f(get<0>(t), get<1>(t), get<2>(t))
template<size_t... Is>
struct IndexSequence { };

// MakeIndexSequence<3>::type is IndexSequence<0, 1, 2>. It counts down, adding
// one number to the front of the list each time:
//
//     <3>  ->  <2, 2>  ->  <1, 1, 2>  ->  <0, 0, 1, 2>
template<size_t Count, size_t... Is>
struct MakeIndexSequence {
    typedef typename MakeIndexSequence<Count - 1, Count - 1, Is...>::type type;
};

template<size_t... Is>
struct MakeIndexSequence<0, Is...> {
    typedef IndexSequence<Is...> type;
};

} // close namespace spectator

#endif
