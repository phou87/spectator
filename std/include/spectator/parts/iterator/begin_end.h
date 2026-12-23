#ifndef SPECTATOR_BEGIN_END
#define SPECTATOR_BEGIN_END

#include "../basic_types.h"

namespace spectator {

// begin(x) and end(x) work on containers, and also on plain arrays, which do
// not have a begin() member function.

template<typename Container>
auto begin(Container &c) -> decltype(c.begin())
{ return c.begin(); }

template<typename Container>
auto begin(const Container &c) -> decltype(c.begin())
{ return c.begin(); }

template<typename Container>
auto end(Container &c) -> decltype(c.end())
{ return c.end(); }

template<typename Container>
auto end(const Container &c) -> decltype(c.end())
{ return c.end(); }

template<typename T, size_t Size>
T *begin(T (&array)[Size])
{ return array; }

template<typename T, size_t Size>
T *end(T (&array)[Size])
{ return array + Size; }

} // close namespace spectator

#endif
