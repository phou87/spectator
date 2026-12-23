#ifndef SPECTATOR_PAIR
#define SPECTATOR_PAIR

#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../type_traits/supported_operations.h"
#include "../type_traits/type_relationships.h"
#include "index_sequence.h"
#include "move_forward.h"
#include "swap.h"

namespace spectator {

// Defined in <tuple>. We only need to know here that it exists.
template<typename... Types>
class tuple;

// Pass this to pair's constructor to say "here are two tuples: build first out
// of the values in one, and second out of the values in the other".
struct piecewise_construct_t { };
constexpr piecewise_construct_t piecewise_construct = piecewise_construct_t();

// Holds two values, which can have different types.
template<typename First, typename Second>
struct pair {
    typedef First first_type;
    typedef Second second_type;

    First first;
    Second second;

    constexpr pair() : first(), second() { }

    pair(const First &a, const Second &b) : first(a), second(b) { }

    // Accepts anything that converts to First and Second, and moves from it if
    // possible. The enable_if makes sure this is only used when that works.
    template<typename U, typename V, typename = typename enable_if<
        is_convertible<U, First>::value && is_convertible<V, Second>::value>::type>
    pair(U &&a, V &&b)
        : first(spectator::forward<U>(a)), second(spectator::forward<V>(b)) { }

    pair(const pair &) = default;
    pair(pair &&) = default;

    // From a pair of other types, such as pair<int, const char *> to
    // pair<long, string>.
    template<typename U, typename V, typename = typename enable_if<
        is_convertible<const U &, First>::value &&
        is_convertible<const V &, Second>::value>::type>
    pair(const pair<U, V> &other) : first(other.first), second(other.second) { }

    template<typename U, typename V, typename = typename enable_if<
        is_convertible<U, First>::value && is_convertible<V, Second>::value>::type>
    pair(pair<U, V> &&other)
        : first(spectator::forward<U>(other.first)),
          second(spectator::forward<V>(other.second)) { }

    // The body of this one is in <tuple>, because it needs a real tuple.
    template<typename... FirstArgs, typename... SecondArgs>
    pair(piecewise_construct_t, tuple<FirstArgs...> firstArgs, tuple<SecondArgs...> secondArgs);

    pair &operator=(const pair &other)
    {
        first = other.first;
        second = other.second;
        return *this;
    }

    pair &operator=(pair &&other)
    noexcept(is_nothrow_move_assignable<First>::value && is_nothrow_move_assignable<Second>::value)
    {
        first = spectator::forward<First>(other.first);
        second = spectator::forward<Second>(other.second);
        return *this;
    }

    template<typename U, typename V>
    pair &operator=(const pair<U, V> &other)
    {
        first = other.first;
        second = other.second;
        return *this;
    }

    template<typename U, typename V>
    pair &operator=(pair<U, V> &&other)
    {
        first = spectator::forward<U>(other.first);
        second = spectator::forward<V>(other.second);
        return *this;
    }

    void swap(pair &other)
    {
        // Inside this function, "swap" would mean the one we are writing. This
        // line makes the general swap visible again.
        using spectator::swap;
        swap(first, other.first);
        swap(second, other.second);
    }

private:
    template<typename... FirstArgs, size_t... FirstIs, typename... SecondArgs, size_t... SecondIs>
    pair(tuple<FirstArgs...> &firstArgs, IndexSequence<FirstIs...>,
         tuple<SecondArgs...> &secondArgs, IndexSequence<SecondIs...>);
};

template<typename First, typename Second>
void swap(pair<First, Second> &a, pair<First, Second> &b)
{ a.swap(b); }

// ---- Comparing: look at first, and only if those are equal look at second ----

template<typename First, typename Second>
bool operator==(const pair<First, Second> &a, const pair<First, Second> &b)
{ return a.first == b.first && a.second == b.second; }

template<typename First, typename Second>
bool operator<(const pair<First, Second> &a, const pair<First, Second> &b)
{
    if (a.first < b.first) return true;
    if (b.first < a.first) return false;
    return a.second < b.second;
}

// The other four can all be written using just == and <.

template<typename First, typename Second>
bool operator!=(const pair<First, Second> &a, const pair<First, Second> &b)
{ return !(a == b); }

template<typename First, typename Second>
bool operator>(const pair<First, Second> &a, const pair<First, Second> &b)
{ return b < a; }

template<typename First, typename Second>
bool operator<=(const pair<First, Second> &a, const pair<First, Second> &b)
{ return !(b < a); }

template<typename First, typename Second>
bool operator>=(const pair<First, Second> &a, const pair<First, Second> &b)
{ return !(a < b); }

// ---- make_pair ----

// Defined in <functional>. It stands in for a reference; see UnwrapReference.
template<typename T>
class reference_wrapper;

// The type that make_pair and make_tuple store for a given argument. That is
// the plain type, except that ref(x) is stored as a real reference to x.
template<typename T>
struct UnwrapReference {
    typedef T type;
};

template<typename T>
struct UnwrapReference<reference_wrapper<T>> {
    typedef T &type;
};

template<typename T>
struct StoredType {
    typedef typename UnwrapReference<typename decay<T>::type>::type type;
};

// Makes a pair without you having to spell out the types.
template<typename First, typename Second>
pair<typename StoredType<First>::type, typename StoredType<Second>::type>
make_pair(First &&first, Second &&second)
{
    return pair<typename StoredType<First>::type, typename StoredType<Second>::type>(
        spectator::forward<First>(first), spectator::forward<Second>(second));
}

} // close namespace spectator

#endif
