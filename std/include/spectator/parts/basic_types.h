#ifndef SPECTATOR_BASIC_TYPES
#define SPECTATOR_BASIC_TYPES

// The type names that nearly every other file needs. The compiler knows them as
// the types of these expressions.

namespace spectator {

typedef decltype(sizeof(0)) size_t;                  // What sizeof gives you.
typedef decltype((char *)0 - (char *)0) ptrdiff_t;   // What pointer - pointer gives you.
typedef decltype(nullptr) nullptr_t;                 // The type of nullptr.

} // close namespace spectator

#endif
