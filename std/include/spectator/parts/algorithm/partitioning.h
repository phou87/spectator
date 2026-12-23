#ifndef SPECTATOR_PARTITIONING
#define SPECTATOR_PARTITIONING

#include "../iterator/iterator_traits.h"
#include "../iterator/moving_iterators.h"
#include "../utility/pair.h"
#include "modifying.h"
#include "searching.h"

// Splitting a range in two: the elements that pass a test go to the front, and
// the ones that fail go to the back.

namespace spectator {

template<typename Iterator, typename Predicate>
bool is_partitioned(Iterator first, Iterator last, Predicate test)
{
    // After the first one that fails, there may not be any that pass.
    first = spectator::find_if_not(first, last, test);
    return spectator::none_of(first, last, test);
}

// Returns the start of the second group.
template<typename Iterator, typename Predicate>
Iterator partition(Iterator first, Iterator last, Predicate test)
{
    first = spectator::find_if_not(first, last, test);
    if (first == last) return last;

    // "first" is always the first element that fails. Each time we find one
    // that passes, swap it in there.
    Iterator it = first;
    for (++it; it != last; ++it) {
        if (test(*it)) {
            spectator::iter_swap(first, it);
            ++first;
        }
    }
    return first;
}

// The same, but both groups keep their original order.
//
// Split the range in two halves and partition each. That gives us:
//
//     pass... fail... | pass... fail...
//
// Now rotate the two blocks in the middle, and we are done.
template<typename Iterator, typename Predicate>
Iterator stable_partition(Iterator first, Iterator last, Predicate test)
{
    first = spectator::find_if_not(first, last, test);
    if (first == last) return last;

    typename iterator_traits<Iterator>::difference_type length = spectator::distance(first, last);
    if (length == 1) return first;   // One element, and it fails the test.

    Iterator middle = spectator::next(first, length / 2);
    Iterator firstFail = spectator::stable_partition(first, middle, test);
    Iterator lastPass = spectator::stable_partition(middle, last, test);
    return spectator::rotate(firstFail, middle, lastPass);
}

template<typename Iterator, typename PassIterator, typename FailIterator, typename Predicate>
pair<PassIterator, FailIterator> partition_copy(
    Iterator first, Iterator last, PassIterator passOut, FailIterator failOut, Predicate test)
{
    for (; first != last; ++first) {
        if (test(*first)) {
            *passOut = *first;
            ++passOut;
        } else {
            *failOut = *first;
            ++failOut;
        }
    }
    return pair<PassIterator, FailIterator>(passOut, failOut);
}

// Finds where the second group starts, in a range that is already partitioned.
//
// This is a binary search. Look at the element in the middle. If it passes,
// then so does everything before it, so continue in the right half. If it
// fails, continue in the left half. With a million elements, this takes only
// about 20 steps.
template<typename Iterator, typename Predicate>
Iterator partition_point(Iterator first, Iterator last, Predicate test)
{
    typename iterator_traits<Iterator>::difference_type length = spectator::distance(first, last);

    while (length > 0) {
        typename iterator_traits<Iterator>::difference_type half = length / 2;
        Iterator middle = spectator::next(first, half);

        if (test(*middle)) {
            first = ++middle;
            length -= half + 1;
        } else {
            length = half;
        }
    }
    return first;
}

} // close namespace spectator

#endif
