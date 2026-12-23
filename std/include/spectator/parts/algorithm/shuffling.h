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

// Changes the range to the next order, in dictionary order. After the last
// one, it starts over with the first (which is sorted) and returns false.
//
//     1 3 5 4 2     Look from the back for the first element that is smaller
//       ^           than the one after it. That is the 3. What comes after it
//                   (5 4 2) is going down, so it has no next order of its own.
//
//     1 4 5 3 2     Swap it with the last element that is larger: the 4.
//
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

// Going the other way is the same as going forward with < turned around.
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

    // Then check that each value appears as often in one as in the other.
    typedef typename iterator_traits<Iterator2>::reference Reference2;
    for (Iterator1 it = first1; it != last1; ++it) {
        // Did we already count this value earlier on?
        Iterator1 earlier = first1;
        while (earlier != it && !isEqual(*earlier, *it)) ++earlier;
        if (earlier != it) continue;

        typename iterator_traits<Iterator1>::difference_type countInFirst = 0;
        for (Iterator1 other = it; other != last1; ++other)
            if (isEqual(*it, *other))
                ++countInFirst;

        if (countInFirst != spectator::count_if(first2, last2, [&](Reference2 element) {
                return static_cast<bool>(isEqual(*it, element));
            }))
            return false;
    }
    return true;
}

template<typename Iterator1, typename Iterator2>
bool is_permutation(Iterator1 first1, Iterator1 last1, Iterator2 first2)
{ return spectator::is_permutation(first1, last1, first2, EqualTo()); }

// ---- Shuffling ----

// To shuffle a deck fairly, choose any card for the first place, then any of
// the remaining cards for the second place, and so on.
//
// randomBelow(n) must return a random number from 0 up to, but not including, n.
template<typename Iterator, typename RandomFunction>
void random_shuffle(Iterator first, Iterator last, RandomFunction &&randomBelow)
{
    typename iterator_traits<Iterator>::difference_type remaining = last - first;
    for (; remaining > 1; --remaining, ++first) {
        typename iterator_traits<Iterator>::difference_type choice = randomBelow(remaining);
        if (choice != 0)
            spectator::iter_swap(first, first + choice);
    }
}

// This uses the random numbers from C, which are not very good, and which are
// the same every time unless you call srand(). Prefer shuffle().
template<typename Iterator>
void random_shuffle(Iterator first, Iterator last)
{
    typedef typename iterator_traits<Iterator>::difference_type Distance;
    spectator::random_shuffle(first, last, [](Distance n) {
        // One rand() may be as small as 15 bits, so we glue two together.
        unsigned long long random = ::rand();
        random = random * (static_cast<unsigned long long>(RAND_MAX) + 1) + ::rand();
        return static_cast<Distance>(random % n);
    });
}

// Returns a random number from 0 up to and including "largest", where every
// number is equally likely. The generator is an object such as std::mt19937:
// call it, and it gives a random number between its min() and its max().
template<typename Generator>
unsigned long long randomUpTo(unsigned long long largest, Generator &generator)
{
    // How many different values can one call give, minus 1?
    const unsigned long long spread = generator.max() - generator.min();

    if (spread < largest) {
        // One call is not enough. Get the high part of the number with another
        // round, then add the low part. Try again if we went over the top.
        const unsigned long long step = spread + 1;
        while (true) {
            unsigned long long high = randomUpTo(largest / step, generator);
            unsigned long long low = generator() - generator.min();
            unsigned long long result = high * step + low;
            if (result <= largest && result >= low) return result;
        }
    }

    if (spread == largest) return generator() - generator.min();

    // Imagine a die with 6 sides, when we want a number from 0 to 3. Just
    // taking the remainder of dividing by 4 would make 0 and 1 come up more
    // often. Instead, we roll again if we get one of the 2 extra sides.
    const unsigned long long choices = largest + 1;
    const unsigned long long timesItFits = spread / choices;
    while (true) {
        unsigned long long random = generator() - generator.min();
        if (random < timesItFits * choices) return random % choices;
    }
}

template<typename Iterator, typename Generator>
void shuffle(Iterator first, Iterator last, Generator &&generator)
{
    typedef typename iterator_traits<Iterator>::difference_type Distance;
    spectator::random_shuffle(first, last, [&](Distance n) {
        return static_cast<Distance>(randomUpTo(n - 1, generator));
    });
}

} // close namespace spectator

#endif
