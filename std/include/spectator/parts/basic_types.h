#ifndef SPECTATOR_BASIC_TYPES
#define SPECTATOR_BASIC_TYPES

// The handful of type names that nearly every other file needs.
//
// None of these are built into the language as keywords, but the language has
// expressions that produce them, so we can ask the compiler for the type.

namespace spectator {

typedef decltype(sizeof(0)) size_t;                  // What sizeof gives you.
typedef decltype((char *)0 - (char *)0) ptrdiff_t;   // What pointer - pointer gives you.
typedef decltype(nullptr) nullptr_t;                 // The type of nullptr.

} // close namespace spectator

#endif
