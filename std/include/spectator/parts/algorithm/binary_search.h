#ifndef SPECTATOR_BINARY_SEARCH
#define SPECTATOR_BINARY_SEARCH

#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../utility/pair.h"
#include "partitioning.h"

// Finding things quickly in a range that is already sorted.
//
//     1  3  5  5  5  8
//           ^        ^
//           |        upper_bound of 5: the first element greater than 5
//           lower_bound of 5: the first element that is not less than 5

namespace spectator {

// A sorted range is partitioned: first come all elements that are less than
// the value, and then all the others. So partition_point can do the work.
template<typename Iterator, typename T, typename Compare>
Iterator lower_bound(Iterator first, Iterator last, const T &value, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::reference Reference;
    return spectator::partition_point(first, last, [&](Reference element) {
        return static_cast<bool>(isLess(element, value));
    });
}

template<typename Iterator, typename T>
Iterator lower_bound(Iterator first, Iterator last, const T &value)
{ return spectator::lower_bound(first, last, value, LessThan()); }

template<typename Iterator, typename T, typename Compare>
Iterator upper_bound(Iterator first, Iterator last, const T &value, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::reference Reference;
    return spectator::partition_point(first, last, [&](Reference element) {
        return !isLess(value, element);
    });
}

template<typename Iterator, typename T>
Iterator upper_bound(Iterator first, Iterator last, const T &value)
{ return spectator::upper_bound(first, last, value, LessThan()); }

// Both at once: the range of all elements that are equal to the value.
template<typename Iterator, typename T, typename Compare>
pair<Iterator, Iterator> equal_range(Iterator first, Iterator last,
                                     const T &value, Compare isLess)
{
    return pair<Iterator, Iterator>(
        spectator::lower_bound(first, last, value, isLess),
        spectator::upper_bound(first, last, value, isLess));
}

template<typename Iterator, typename T>
pair<Iterator, Iterator> equal_range(Iterator first, Iterator last, const T &value)
{ return spectator::equal_range(first, last, value, LessThan()); }

// Only tells you if the value is there. To know where, use lower_bound.
template<typename Iterator, typename T, typename Compare>
bool binary_search(Iterator first, Iterator last, const T &value, Compare isLess)
{
    // This finds the first element that is not less than the value. If it is
    // not greater either, then it must be equal.
    first = spectator::lower_bound(first, last, value, isLess);
    return first != last && !isLess(value, *first);
}

template<typename Iterator, typename T>
bool binary_search(Iterator first, Iterator last, const T &value)
{ return spectator::binary_search(first, last, value, LessThan()); }

} // close namespace spectator

#endif
