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
// This combines three ways of sorting, to get the best of each:
//
//   quicksort        The fastest in practice, but very slow on unlucky input.
//   heap sort        A bit slower, but never unlucky. It is our safety net.
//   insertion sort   The fastest when there are only a few elements.
//
// The combination is called introsort.

// Insertion sort: the way you sort playing cards in your hand. Take the next
// card, shift the bigger ones over to make room, and put it in the gap.
template<typename Iterator, typename Compare>
void insertionSort(Iterator first, Iterator last, Compare &isLess)
{
    if (first == last) return;

    for (Iterator current = first + 1; current != last; ++current) {
        typename iterator_traits<Iterator>::value_type value = spectator::move(*current);
        Iterator gap = current;
        while (gap != first && isLess(value, *(gap - 1))) {
            *gap = spectator::move(*(gap - 1));
            --gap;
        }
        *gap = spectator::move(value);
    }
}

// The step that makes quicksort work. Choose one element, called the pivot.
// Put everything smaller to its left, and everything larger to its right.
// The pivot is then in its final place, and we return where that is.
template<typename Iterator, typename Compare>
Iterator partitionAroundPivot(Iterator first, Iterator last, Compare &isLess)
{
    // The best pivot is the median, but that is too much work to find. We take
    // the middle one out of three elements, and keep it at the front for now.
    Iterator middle = first + (last - first) / 2;
    Iterator back = last - 1;
    if (isLess(*middle, *first)) spectator::iter_swap(middle, first);
    if (isLess(*back, *middle)) spectator::iter_swap(back, middle);
    if (isLess(*middle, *first)) spectator::iter_swap(middle, first);
    spectator::iter_swap(first, middle);

    // Everything before "left" is on the correct side, and so is everything
    // from "right" onwards. Work inwards from both ends until they meet.
    Iterator left = first + 1;
    Iterator right = last;
    while (true) {
        while (left < right && isLess(*left, *first)) ++left;
        while (left < right && isLess(*first, *(right - 1))) --right;

        // Both are stuck on an element that is on the wrong side. (Or on one
        // that is equal to the pivot. Those are fine on either side.)
        if (right - left < 2) break;
        spectator::iter_swap(left, right - 1);
        ++left;
        --right;
    }

    // If one element is left over, then it equals the pivot.
    if (left < right) ++left;

    // Put the pivot between the two groups.
    spectator::iter_swap(first, left - 1);
    return left - 1;
}

template<typename Iterator, typename Compare>
void introSort(Iterator first, Iterator last, int splitsAllowed, Compare &isLess)
{
    const int fewElements = 16;

    while (last - first > fewElements) {
        if (splitsAllowed == 0) {
            // Too many splits means that they have been very uneven. Stop
            // gambling, and use the method that is never slow.
            spectator::make_heap(first, last, isLess);
            spectator::sort_heap(first, last, isLess);
            return;
        }
        --splitsAllowed;

        // Sort the right side with a new call, then go around the loop again
        // to do the left side.
        Iterator pivot = partitionAroundPivot(first, last, isLess);
        introSort(pivot + 1, last, splitsAllowed, isLess);
        last = pivot;
    }
    insertionSort(first, last, isLess);
}

template<typename Iterator, typename Compare>
void sort(Iterator first, Iterator last, Compare isLess)
{
    // If every split were perfectly even, we would need log2(length) of them.
    // We allow twice that many.
    int splitsAllowed = 0;
    for (typename iterator_traits<Iterator>::difference_type length = last - first;
         length > 1; length /= 2)
        splitsAllowed += 2;

    introSort(first, last, splitsAllowed, isLess);
}

template<typename Iterator>
void sort(Iterator first, Iterator last)
{ spectator::sort(first, last, LessThan()); }

// ---- stable_sort: elements that are equal keep their original order ----

// Joins two sorted halves that are next to each other. The left half has to
// move out of the way first, so that there is space to put the results.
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
        // Only take from the right if it is really smaller. When they are
        // equal the left one goes first, and that is what makes it stable.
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
    const int fewElements = 16;
    if (last - first <= fewElements) {
        insertionSort(first, last, isLess);
        return;
    }

    Iterator middle = first + (last - first) / 2;
    spectator::stable_sort(first, middle, isLess);
    spectator::stable_sort(middle, last, isLess);
    spectator::inplace_merge(first, middle, last, isLess);
}

template<typename Iterator>
void stable_sort(Iterator first, Iterator last)
{ spectator::stable_sort(first, last, LessThan()); }

// ---- Sorting only a part ----

// Puts the smallest elements, in order, in [first, middle). The rest end up
// after that, in no particular order.
template<typename Iterator, typename Compare>
void partial_sort(Iterator first, Iterator middle, Iterator last, Compare isLess)
{
    if (first == middle) return;

    // Keep the best elements so far in a heap. Its top is the worst of those,
    // so when something better comes along, that is the one to throw out.
    spectator::make_heap(first, middle, isLess);
    for (Iterator it = middle; it != last; ++it) {
        if (isLess(*it, *first)) {
            spectator::iter_swap(it, first);
            typename iterator_traits<Iterator>::difference_type top = 0;
            siftDown(first, middle - first, top, isLess);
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
            typename iterator_traits<OutIterator>::difference_type top = 0;
            siftDown(firstOut, out - firstOut, top, isLess);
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
// This is quicksort, except that we only continue on the side that has nth.
template<typename Iterator, typename Compare>
void nth_element(Iterator first, Iterator nth, Iterator last, Compare isLess)
{
    if (nth == last) return;

    const int fewElements = 16;
    while (last - first > fewElements) {
        Iterator pivot = partitionAroundPivot(first, last, isLess);
        if (pivot == nth) return;
        if (pivot < nth) first = pivot + 1;
        else last = pivot;
    }
    insertionSort(first, last, isLess);
}

template<typename Iterator>
void nth_element(Iterator first, Iterator nth, Iterator last)
{ spectator::nth_element(first, nth, last, LessThan()); }

} // close namespace spectator

#endif
