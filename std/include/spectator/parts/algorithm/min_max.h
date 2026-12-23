#ifndef SPECTATOR_MIN_MAX
#define SPECTATOR_MIN_MAX

#include "../../initializer_list"
#include "../functional/comparisons.h"
#include "../utility/pair.h"

// Finding the smallest and the largest.

namespace spectator {

// ---- In a range. These return the position, not the value. ----

template<typename Iterator, typename Compare>
Iterator min_element(Iterator first, Iterator last, Compare isLess)
{
    if (first == last) return last;

    Iterator smallest = first;
    for (++first; first != last; ++first)
        if (isLess(*first, *smallest))
            smallest = first;
    return smallest;
}

template<typename Iterator>
Iterator min_element(Iterator first, Iterator last)
{ return spectator::min_element(first, last, LessThan()); }

template<typename Iterator, typename Compare>
Iterator max_element(Iterator first, Iterator last, Compare isLess)
{
    if (first == last) return last;

    Iterator largest = first;
    for (++first; first != last; ++first)
        if (isLess(*largest, *first))
            largest = first;
    return largest;
}

template<typename Iterator>
Iterator max_element(Iterator first, Iterator last)
{ return spectator::max_element(first, last, LessThan()); }

// Finds both at once.
//
// Doing it separately takes 2 comparisons per element. We need only 3 for
// every 2 elements: compare the two with each other, then the smaller one with
// the smallest so far, and the larger one with the largest so far.
template<typename Iterator, typename Compare>
pair<Iterator, Iterator> minmax_element(Iterator first, Iterator last, Compare isLess)
{
    pair<Iterator, Iterator> result(first, first);
    if (first == last) return result;
    ++first;

    while (first != last) {
        Iterator smaller = first;
        Iterator larger = first;
        ++first;

        if (first != last) {
            if (isLess(*first, *smaller)) smaller = first;
            else larger = first;
            ++first;
        }

        if (isLess(*smaller, *result.first)) result.first = smaller;
        if (!isLess(*larger, *result.second)) result.second = larger;
    }
    return result;
}

template<typename Iterator>
pair<Iterator, Iterator> minmax_element(Iterator first, Iterator last)
{ return spectator::minmax_element(first, last, LessThan()); }

// ---- Of two values. If they are equal, min and max both return a. ----

template<typename T, typename Compare>
const T &min(const T &a, const T &b, Compare isLess)
{ return isLess(b, a) ? b : a; }

template<typename T>
const T &min(const T &a, const T &b)
{ return b < a ? b : a; }

template<typename T, typename Compare>
const T &max(const T &a, const T &b, Compare isLess)
{ return isLess(a, b) ? b : a; }

template<typename T>
const T &max(const T &a, const T &b)
{ return a < b ? b : a; }

template<typename T, typename Compare>
pair<const T &, const T &> minmax(const T &a, const T &b, Compare isLess)
{
    if (isLess(b, a))
        return pair<const T &, const T &>(b, a);
    return pair<const T &, const T &>(a, b);
}

template<typename T>
pair<const T &, const T &> minmax(const T &a, const T &b)
{ return spectator::minmax(a, b, LessThan()); }

// ---- Of a list in braces, as in max({3, 1, 4}). It must not be empty. ----

template<typename T, typename Compare>
T min(initializer_list<T> list, Compare isLess)
{ return *spectator::min_element(list.begin(), list.end(), isLess); }

template<typename T>
T min(initializer_list<T> list)
{ return *spectator::min_element(list.begin(), list.end()); }

template<typename T, typename Compare>
T max(initializer_list<T> list, Compare isLess)
{ return *spectator::max_element(list.begin(), list.end(), isLess); }

template<typename T>
T max(initializer_list<T> list)
{ return *spectator::max_element(list.begin(), list.end()); }

template<typename T, typename Compare>
pair<T, T> minmax(initializer_list<T> list, Compare isLess)
{
    pair<const T *, const T *> found =
        spectator::minmax_element(list.begin(), list.end(), isLess);
    return pair<T, T>(*found.first, *found.second);
}

template<typename T>
pair<T, T> minmax(initializer_list<T> list)
{ return spectator::minmax(list, LessThan()); }

} // close namespace spectator

#endif
