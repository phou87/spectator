#ifndef SPECTATOR_COMPARE_RANGES
#define SPECTATOR_COMPARE_RANGES

#include "../functional/comparisons.h"
#include "../utility/pair.h"

// Comparing one range with another.

namespace spectator {

// Finds the first position where the two ranges differ.
template<typename Iterator1, typename Iterator2, typename Predicate>
pair<Iterator1, Iterator2> mismatch(Iterator1 first1, Iterator1 last1,
                                    Iterator2 first2, Predicate isEqual)
{
    while (first1 != last1 && isEqual(*first1, *first2)) {
        ++first1;
        ++first2;
    }
    return pair<Iterator1, Iterator2>(first1, first2);
}

template<typename Iterator1, typename Iterator2>
pair<Iterator1, Iterator2> mismatch(Iterator1 first1, Iterator1 last1, Iterator2 first2)
{ return spectator::mismatch(first1, last1, first2, EqualTo()); }

// The second range must be at least as long as the first.
template<typename Iterator1, typename Iterator2, typename Predicate>
bool equal(Iterator1 first1, Iterator1 last1, Iterator2 first2, Predicate isEqual)
{
    for (; first1 != last1; ++first1, ++first2)
        if (!isEqual(*first1, *first2))
            return false;
    return true;
}

template<typename Iterator1, typename Iterator2>
bool equal(Iterator1 first1, Iterator1 last1, Iterator2 first2)
{ return spectator::equal(first1, last1, first2, EqualTo()); }

// Does the first range come before the second one in the dictionary? The first
// difference decides. If there is none, then the shorter one goes first.
template<typename Iterator1, typename Iterator2, typename Compare>
bool lexicographical_compare(Iterator1 first1, Iterator1 last1,
                             Iterator2 first2, Iterator2 last2, Compare isLess)
{
    for (; first1 != last1 && first2 != last2; ++first1, ++first2) {
        if (isLess(*first1, *first2)) return true;
        if (isLess(*first2, *first1)) return false;
    }
    return first1 == last1 && first2 != last2;
}

template<typename Iterator1, typename Iterator2>
bool lexicographical_compare(Iterator1 first1, Iterator1 last1,
                             Iterator2 first2, Iterator2 last2)
{ return spectator::lexicographical_compare(first1, last1, first2, last2, LessThan()); }

} // close namespace spectator

#endif
