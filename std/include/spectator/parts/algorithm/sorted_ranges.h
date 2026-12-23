#ifndef SPECTATOR_SORTED_RANGES
#define SPECTATOR_SORTED_RANGES

#include "../functional/comparisons.h"
#include "modifying.h"

// Combining two sorted ranges.
//
// These all work in the same way. Look at the front element of both ranges,
// and take the smaller one. Because the ranges are sorted, that must be the
// smallest element that is left. The functions only differ in what they do
// with elements that are in one range, in the other, or in both.

namespace spectator {

// All elements of both. If two are equal, the one from the first range goes
// first, which makes this usable for a stable sort.
template<typename Iterator1, typename Iterator2, typename OutIterator, typename Compare>
OutIterator merge(Iterator1 first1, Iterator1 last1,
                  Iterator2 first2, Iterator2 last2, OutIterator out, Compare isLess)
{
    for (; first1 != last1 && first2 != last2; ++out) {
        if (isLess(*first2, *first1)) {
            *out = *first2;
            ++first2;
        } else {
            *out = *first1;
            ++first1;
        }
    }
    // At least one of the ranges is empty now, so one of these does nothing.
    out = spectator::copy(first1, last1, out);
    return spectator::copy(first2, last2, out);
}

template<typename Iterator1, typename Iterator2, typename OutIterator>
OutIterator merge(Iterator1 first1, Iterator1 last1,
                  Iterator2 first2, Iterator2 last2, OutIterator out)
{ return spectator::merge(first1, last1, first2, last2, out, LessThan()); }

// Is everything in the second range also in the first?
template<typename Iterator1, typename Iterator2, typename Compare>
bool includes(Iterator1 first1, Iterator1 last1,
              Iterator2 first2, Iterator2 last2, Compare isLess)
{
    for (; first2 != last2; ++first1) {
        if (first1 == last1) return false;
        if (isLess(*first2, *first1)) return false;   // We went past it.
        if (!isLess(*first1, *first2)) ++first2;      // Found it.
    }
    return true;
}

template<typename Iterator1, typename Iterator2>
bool includes(Iterator1 first1, Iterator1 last1, Iterator2 first2, Iterator2 last2)
{ return spectator::includes(first1, last1, first2, last2, LessThan()); }

// Elements that are in either one. If it is in both, it is taken only once.
template<typename Iterator1, typename Iterator2, typename OutIterator, typename Compare>
OutIterator set_union(Iterator1 first1, Iterator1 last1,
                      Iterator2 first2, Iterator2 last2, OutIterator out, Compare isLess)
{
    for (; first1 != last1 && first2 != last2; ++out) {
        if (isLess(*first2, *first1)) {
            *out = *first2;
            ++first2;
        } else {
            *out = *first1;
            if (!isLess(*first1, *first2)) ++first2;   // They are equal, so skip one.
            ++first1;
        }
    }
    out = spectator::copy(first1, last1, out);
    return spectator::copy(first2, last2, out);
}

template<typename Iterator1, typename Iterator2, typename OutIterator>
OutIterator set_union(Iterator1 first1, Iterator1 last1,
                      Iterator2 first2, Iterator2 last2, OutIterator out)
{ return spectator::set_union(first1, last1, first2, last2, out, LessThan()); }

// Elements that are in both.
template<typename Iterator1, typename Iterator2, typename OutIterator, typename Compare>
OutIterator set_intersection(Iterator1 first1, Iterator1 last1,
                             Iterator2 first2, Iterator2 last2, OutIterator out, Compare isLess)
{
    while (first1 != last1 && first2 != last2) {
        if (isLess(*first1, *first2)) {
            ++first1;
        } else if (isLess(*first2, *first1)) {
            ++first2;
        } else {
            *out = *first1;
            ++out;
            ++first1;
            ++first2;
        }
    }
    return out;
}

template<typename Iterator1, typename Iterator2, typename OutIterator>
OutIterator set_intersection(Iterator1 first1, Iterator1 last1,
                             Iterator2 first2, Iterator2 last2, OutIterator out)
{ return spectator::set_intersection(first1, last1, first2, last2, out, LessThan()); }

// Elements that are in the first, but not in the second.
template<typename Iterator1, typename Iterator2, typename OutIterator, typename Compare>
OutIterator set_difference(Iterator1 first1, Iterator1 last1,
                           Iterator2 first2, Iterator2 last2, OutIterator out, Compare isLess)
{
    while (first1 != last1 && first2 != last2) {
        if (isLess(*first1, *first2)) {
            *out = *first1;
            ++out;
            ++first1;
        } else if (isLess(*first2, *first1)) {
            ++first2;
        } else {
            ++first1;
            ++first2;
        }
    }
    return spectator::copy(first1, last1, out);
}

template<typename Iterator1, typename Iterator2, typename OutIterator>
OutIterator set_difference(Iterator1 first1, Iterator1 last1,
                           Iterator2 first2, Iterator2 last2, OutIterator out)
{ return spectator::set_difference(first1, last1, first2, last2, out, LessThan()); }

// Elements that are in exactly one of them.
template<typename Iterator1, typename Iterator2, typename OutIterator, typename Compare>
OutIterator set_symmetric_difference(
    Iterator1 first1, Iterator1 last1,
    Iterator2 first2, Iterator2 last2, OutIterator out, Compare isLess)
{
    while (first1 != last1 && first2 != last2) {
        if (isLess(*first1, *first2)) {
            *out = *first1;
            ++out;
            ++first1;
        } else if (isLess(*first2, *first1)) {
            *out = *first2;
            ++out;
            ++first2;
        } else {
            ++first1;
            ++first2;
        }
    }
    out = spectator::copy(first1, last1, out);
    return spectator::copy(first2, last2, out);
}

template<typename Iterator1, typename Iterator2, typename OutIterator>
OutIterator set_symmetric_difference(Iterator1 first1, Iterator1 last1,
                                     Iterator2 first2, Iterator2 last2, OutIterator out)
{ return spectator::set_symmetric_difference(first1, last1, first2, last2, out, LessThan()); }

} // close namespace spectator

#endif
