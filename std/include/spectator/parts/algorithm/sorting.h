#ifndef SPECTATOR_SORTING
#define SPECTATOR_SORTING

#include "../../vector"
#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/move_iterator.h"
#include "../iterator/moving_iterators.h"
#include "../utility/move_forward.h"
#include "heap.h"
#include "modifying.h"
#include "partitioning.h"
#include "sorted_ranges.h"

namespace spectator {

// ---- Checking ----

template<typename Iterator, typename Compare>
Iterator is_sorted_until(Iterator first, Iterator last, Compare isLess)
{
    if (first == last) return last;

    Iterator following = first;
    for (++following; following != last; ++first, ++following)
        if (isLess(*following, *first))
            return following;
    return last;
}

template<typename Iterator>
Iterator is_sorted_until(Iterator first, Iterator last)
{ return spectator::is_sorted_until(first, last, LessThan()); }

template<typename Iterator, typename Compare>
bool is_sorted(Iterator first, Iterator last, Compare isLess)
{ return spectator::is_sorted_until(first, last, isLess) == last; }

template<typename Iterator>
bool is_sorted(Iterator first, Iterator last)
{ return spectator::is_sorted(first, last, LessThan()); }

// ---- sort ----
//
// Heap sort: make a heap, then keep taking out the largest. (See heap.h.) Real
// libraries mostly use quicksort, which is faster, but needs a safety net because it
// is very slow on unlucky input.
template<typename Iterator, typename Compare>
void sort(Iterator first, Iterator last, Compare isLess)
{
    spectator::make_heap(first, last, isLess);
    spectator::sort_heap(first, last, isLess);
}

template<typename Iterator>
void sort(Iterator first, Iterator last)
{ spectator::sort(first, last, LessThan()); }

// ---- stable_sort: elements that are equal keep their original order ----

// Joins two sorted halves that are next to each other. The left half moves out
// of the way first, to make space for the results.
template<typename Iterator, typename Compare>
void inplace_merge(Iterator first, Iterator middle, Iterator last, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::value_type Value;
    vector<Value> left(spectator::make_move_iterator(first),
                       spectator::make_move_iterator(middle));

    typename vector<Value>::iterator fromLeft = left.begin();
    Iterator fromRight = middle;
    Iterator out = first;

    while (fromLeft != left.end() && fromRight != last) {
        // If they are equal, the left one goes first. That makes it stable.
        if (isLess(*fromRight, *fromLeft)) {
            *out = spectator::move(*fromRight);
            ++fromRight;
        } else {
            *out = spectator::move(*fromLeft);
            ++fromLeft;
        }
        ++out;
    }

    // If anything is left over on the right, it is already in place.
    spectator::move(fromLeft, left.end(), out);
}

template<typename Iterator>
void inplace_merge(Iterator first, Iterator middle, Iterator last)
{ spectator::inplace_merge(first, middle, last, LessThan()); }

// Merge sort: sort each half, then merge the halves.
template<typename Iterator, typename Compare>
void stable_sort(Iterator first, Iterator last, Compare isLess)
{
    if (last - first < 2) return;

    Iterator middle = first + (last - first) / 2;
    spectator::stable_sort(first, middle, isLess);
    spectator::stable_sort(middle, last, isLess);
    spectator::inplace_merge(first, middle, last, isLess);
}

template<typename Iterator>
void stable_sort(Iterator first, Iterator last)
{ spectator::stable_sort(first, last, LessThan()); }

// ---- Sorting only a part ----

// Puts the smallest elements, in order, in [first, middle). The rest go after
// that, in no particular order.
template<typename Iterator, typename Compare>
void partial_sort(Iterator first, Iterator middle, Iterator last, Compare isLess)
{
    if (first == middle) return;

    // The heap has the smallest elements so far. Its top is the largest of those, so
    // when something smaller comes along, throw out the top.
    spectator::make_heap(first, middle, isLess);
    for (Iterator it = middle; it != last; ++it) {
        if (isLess(*it, *first)) {
            spectator::iter_swap(it, first);
            siftDown(first, middle - first, 0, isLess);
        }
    }
    spectator::sort_heap(first, middle, isLess);
}

template<typename Iterator>
void partial_sort(Iterator first, Iterator middle, Iterator last)
{ spectator::partial_sort(first, middle, last, LessThan()); }

// The same, but it copies the results to [firstOut, lastOut).
template<typename Iterator, typename OutIterator, typename Compare>
OutIterator partial_sort_copy(Iterator first, Iterator last,
                              OutIterator firstOut, OutIterator lastOut, Compare isLess)
{
    OutIterator out = firstOut;
    for (; first != last && out != lastOut; ++first, ++out)
        *out = *first;
    if (firstOut == out) return out;

    spectator::make_heap(firstOut, out, isLess);
    for (; first != last; ++first) {
        if (isLess(*first, *firstOut)) {
            *firstOut = *first;
            siftDown(firstOut, out - firstOut, 0, isLess);
        }
    }
    spectator::sort_heap(firstOut, out, isLess);
    return out;
}

template<typename Iterator, typename OutIterator>
OutIterator partial_sort_copy(Iterator first, Iterator last,
                              OutIterator firstOut, OutIterator lastOut)
{ return spectator::partial_sort_copy(first, last, firstOut, lastOut, LessThan()); }

// Puts the right element at position "nth": the one that would be there if
// everything were sorted. Smaller ones go before it, and larger ones after.
//
// Choose an element, called the pivot, and make three groups:
//
//     [ smaller than the pivot | equal to the pivot | larger than the pivot ]
//
// Then continue with the group that has nth.
template<typename Iterator, typename Compare>
void nth_element(Iterator first, Iterator nth, Iterator last, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::reference Reference;

    while (last - first > 1) {
        // Any element will do as the pivot. (But the middle one is a bad choice if the
        // elements go up and then down.) Keep it at the front for now.
        spectator::iter_swap(first, first + (last - first) / 3);
        Iterator equal = spectator::partition(first + 1, last,
            [&](Reference element) { return isLess(element, *first); });
        Iterator larger = spectator::partition(equal, last,
            [&](Reference element) { return !isLess(*first, element); });
        --equal;
        spectator::iter_swap(first, equal);

        if (nth < equal) last = equal;
        else if (nth < larger) return;
        else first = larger;
    }
}

template<typename Iterator>
void nth_element(Iterator first, Iterator nth, Iterator last)
{ spectator::nth_element(first, nth, last, LessThan()); }

} // close namespace spectator

#endif
