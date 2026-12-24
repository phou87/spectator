#ifndef SPECTATOR_SHUFFLING
#define SPECTATOR_SHUFFLING

#include <cstdlib>
#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/moving_iterators.h"
#include "../type_traits/reference_modifiers.h"
#include "binary_search.h"
#include "compare_ranges.h"
#include "modifying.h"
#include "searching.h"

// Permutations: the different orders that the same elements can be in.

namespace spectator {

// ---- Going through all of the permutations ----

// Changes the range to the next order, in dictionary order. After the last one, it
// starts over with the first (which is sorted) and returns false.
//
//     1 3 5 4 2     Look from the back for the first element that is smaller
//       ^           than the one after it: the 3.
//     1 4 5 3 2     Swap it with the last element that is larger: the 4.
//     1 4 2 3 5     Reverse everything after it, to get the smallest order.
template<typename Iterator, typename Compare>
bool next_permutation(Iterator first, Iterator last, Compare isLess)
{
    if (first == last) return false;

    Iterator following = last;
    Iterator it = --following;
    while (it != first) {
        following = it;
        --it;
        if (isLess(*it, *following)) {
            Iterator larger = last;
            do {
                --larger;
            } while (!isLess(*it, *larger));

            spectator::iter_swap(it, larger);
            spectator::reverse(following, last);
            return true;
        }
    }
    spectator::reverse(first, last);
    return false;
}

template<typename Iterator>
bool next_permutation(Iterator first, Iterator last)
{ return spectator::next_permutation(first, last, LessThan()); }

// Going back is the same as going forward with < turned around.
template<typename Iterator, typename Compare>
bool prev_permutation(Iterator first, Iterator last, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::reference Reference;
    return spectator::next_permutation(first, last, [&](Reference a, Reference b) {
        return static_cast<bool>(isLess(b, a));
    });
}

template<typename Iterator>
bool prev_permutation(Iterator first, Iterator last)
{ return spectator::prev_permutation(first, last, LessThan()); }

// Do the two ranges have the same elements, whatever the order?
template<typename Iterator1, typename Iterator2, typename Predicate>
bool is_permutation(Iterator1 first1, Iterator1 last1, Iterator2 first2, Predicate isEqual)
{
    // Skip the part at the front that is the same.
    while (first1 != last1 && isEqual(*first1, *first2)) {
        ++first1;
        ++first2;
    }

    Iterator2 last2 = spectator::next(first2, spectator::distance(first1, last1));

    // Then each value must appear as often in one as in the other.
    typedef typename iterator_traits<Iterator1>::reference Reference1;
    typedef typename iterator_traits<Iterator2>::reference Reference2;
    for (Iterator1 it = first1; it != last1; ++it) {
        if (spectator::count_if(first1, last1, [&](Reference1 a) { return isEqual(*it, a); }) !=
            spectator::count_if(first2, last2, [&](Reference2 b) { return isEqual(*it, b); }))
            return false;
    }
    return true;
}

template<typename Iterator1, typename Iterator2>
bool is_permutation(Iterator1 first1, Iterator1 last1, Iterator2 first2)
{ return spectator::is_permutation(first1, last1, first2, EqualTo()); }

// ---- Shuffling ----

// To shuffle a deck fairly, choose any card for the first place, then any of the
// remaining cards for the second place, and so on.
//
// choose(n) must return a random number from 0 up to, but not including, n.
template<typename Iterator, typename RandomFunction>
void random_shuffle(Iterator first, Iterator last, RandomFunction &&choose)
{
    typename iterator_traits<Iterator>::difference_type remaining = last - first;
    for (; remaining > 1; --remaining, ++first) {
        typename iterator_traits<Iterator>::difference_type choice = choose(remaining);
        spectator::iter_swap(first, first + choice);
    }
}

// The random numbers from C are not very good, so prefer shuffle().
template<typename Iterator>
void random_shuffle(Iterator first, Iterator last)
{
    typedef typename iterator_traits<Iterator>::difference_type Distance;
    spectator::random_shuffle(first, last, [](Distance n) {
        return static_cast<Distance>(::rand() % n);
    });
}

// Returns a random number from 0 up to, but not including, "choices". A generator is
// an object such as std::mt19937. It works like a die: call it, and it gives a number
// from its min() to its max().
template<typename Generator>
unsigned long long randomBelow(unsigned long long choices, Generator &generator)
{
    const unsigned long long sides = generator.max() - generator.min() + 1ULL;
    while (true) {
        // Roll until the number can be large enough. Each roll is one more digit.
        unsigned long long random = 0;
        unsigned long long largest = 0;
        while (largest < choices) {
            random = random * sides + (generator() - generator.min());
            largest = largest * sides + (sides - 1);
        }

        // With 6 sides and 4 choices, the remainders 0 and 1 would come up too
        // often. So only use the first 4 sides, and otherwise start again.
        if (random < largest / choices * choices) return random % choices;
    }
}

template<typename Iterator, typename Generator>
void shuffle(Iterator first, Iterator last, Generator &&generator)
{
    typedef typename iterator_traits<Iterator>::difference_type Distance;
    spectator::random_shuffle(first, last, [&](Distance n) {
        return static_cast<Distance>(randomBelow(n, generator));
    });
}

} // close namespace spectator

#endif
