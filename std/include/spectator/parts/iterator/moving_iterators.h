#ifndef SPECTATOR_MOVING_ITERATORS
#define SPECTATOR_MOVING_ITERATORS

#include "iterator_traits.h"

// Moving iterators along, and measuring how far apart they are.

namespace spectator {

// ---- distance: how many steps is it from first to last? ----

// For most iterators, the only way to find out is to walk there and count.
template<typename Iterator>
typename iterator_traits<Iterator>::difference_type
distanceHelper(Iterator first, Iterator last, input_iterator_tag)
{
    typename iterator_traits<Iterator>::difference_type steps = 0;
    for (; first != last; ++first)
        ++steps;
    return steps;
}

// Random access iterators can simply subtract.
template<typename Iterator>
typename iterator_traits<Iterator>::difference_type
distanceHelper(Iterator first, Iterator last, random_access_iterator_tag)
{ return last - first; }

template<typename Iterator>
typename iterator_traits<Iterator>::difference_type distance(Iterator first, Iterator last)
{
    // The tag is an empty object. All it does is choose the overload.
    return distanceHelper(first, last,
                          typename iterator_traits<Iterator>::iterator_category());
}

// ---- advance: take this many steps ----

template<typename Iterator, typename Distance>
void advanceHelper(Iterator &it, Distance steps, input_iterator_tag)
{
    for (; steps > 0; --steps)
        ++it;
}

template<typename Iterator, typename Distance>
void advanceHelper(Iterator &it, Distance steps, bidirectional_iterator_tag)
{
    for (; steps > 0; --steps)
        ++it;
    for (; steps < 0; ++steps)
        --it;
}

template<typename Iterator, typename Distance>
void advanceHelper(Iterator &it, Distance steps, random_access_iterator_tag)
{ it += steps; }

template<typename Iterator, typename Distance>
void advance(Iterator &it, Distance steps)
{
    typename iterator_traits<Iterator>::difference_type signedSteps = steps;
    advanceHelper(it, signedSteps, typename iterator_traits<Iterator>::iterator_category());
}

// ---- next and prev: like advance, but they leave the original alone ----

template<typename Iterator>
Iterator next(Iterator it, typename iterator_traits<Iterator>::difference_type steps = 1)
{
    spectator::advance(it, steps);
    return it;
}

template<typename Iterator>
Iterator prev(Iterator it, typename iterator_traits<Iterator>::difference_type steps = 1)
{
    spectator::advance(it, -steps);
    return it;
}

} // close namespace spectator

#endif
