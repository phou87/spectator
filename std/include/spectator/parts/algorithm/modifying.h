#ifndef SPECTATOR_MODIFYING
#define SPECTATOR_MODIFYING

#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/moving_iterators.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"
#include "searching.h"

// Copying, filling, replacing, removing and reordering.
//
// Functions that write to an "out" iterator return the position just past the
// last thing that they wrote.

namespace spectator {

// ---- Copying and moving ----

template<typename Iterator, typename OutIterator>
OutIterator copy(Iterator first, Iterator last, OutIterator out)
{
    for (; first != last; ++first, ++out)
        *out = *first;
    return out;
}

template<typename Iterator, typename Size, typename OutIterator>
OutIterator copy_n(Iterator first, Size count, OutIterator out)
{
    if (count <= 0) return out;

    *out = *first;
    ++out;
    // Stepping only when there is more to copy matters for iterators that
    // read from somewhere, because each step would use up one more item.
    for (--count; count > 0; --count, ++out) {
        ++first;
        *out = *first;
    }
    return out;
}

template<typename Iterator, typename OutIterator, typename Predicate>
OutIterator copy_if(Iterator first, Iterator last, OutIterator out, Predicate test)
{
    for (; first != last; ++first) {
        if (test(*first)) {
            *out = *first;
            ++out;
        }
    }
    return out;
}

// Copies starting from the back. Here "lastOut" is the END of the destination.
//
// You need this when the destination overlaps the source and is further along.
// Copying from the front would overwrite elements before they were copied.
template<typename Iterator, typename OutIterator>
OutIterator copy_backward(Iterator first, Iterator last, OutIterator lastOut)
{
    while (first != last)
        *--lastOut = *--last;
    return lastOut;
}

// These have the same name as the move() in <utility>, but they are something
// else: they move every element of a range to a new place.
template<typename Iterator, typename OutIterator>
OutIterator move(Iterator first, Iterator last, OutIterator out)
{
    for (; first != last; ++first, ++out)
        *out = spectator::move(*first);
    return out;
}

template<typename Iterator, typename OutIterator>
OutIterator move_backward(Iterator first, Iterator last, OutIterator lastOut)
{
    while (first != last)
        *--lastOut = spectator::move(*--last);
    return lastOut;
}

// ---- Swapping ----

template<typename Iterator1, typename Iterator2>
void iter_swap(Iterator1 a, Iterator2 b)
{ swap(*a, *b); }

template<typename Iterator1, typename Iterator2>
Iterator2 swap_ranges(Iterator1 first1, Iterator1 last1, Iterator2 first2)
{
    for (; first1 != last1; ++first1, ++first2)
        spectator::iter_swap(first1, first2);
    return first2;
}

// ---- Calculating new values ----

template<typename Iterator, typename OutIterator, typename Function>
OutIterator transform(Iterator first, Iterator last, OutIterator out, Function function)
{
    for (; first != last; ++first, ++out)
        *out = function(*first);
    return out;
}

template<typename Iterator1, typename Iterator2, typename OutIterator, typename Function>
OutIterator transform(Iterator1 first1, Iterator1 last1, Iterator2 first2,
                      OutIterator out, Function function)
{
    for (; first1 != last1; ++first1, ++first2, ++out)
        *out = function(*first1, *first2);
    return out;
}

template<typename Iterator, typename T>
void fill(Iterator first, Iterator last, const T &value)
{
    for (; first != last; ++first)
        *first = value;
}

template<typename OutIterator, typename Size, typename T>
OutIterator fill_n(OutIterator out, Size count, const T &value)
{
    for (; count > 0; --count, ++out)
        *out = value;
    return out;
}

template<typename Iterator, typename Function>
void generate(Iterator first, Iterator last, Function function)
{
    for (; first != last; ++first)
        *first = function();
}

template<typename OutIterator, typename Size, typename Function>
OutIterator generate_n(OutIterator out, Size count, Function function)
{
    for (; count > 0; --count, ++out)
        *out = function();
    return out;
}

// ---- Replacing ----

template<typename Iterator, typename T>
void replace(Iterator first, Iterator last, const T &oldValue, const T &newValue)
{
    for (; first != last; ++first)
        if (*first == oldValue)
            *first = newValue;
}

template<typename Iterator, typename Predicate, typename T>
void replace_if(Iterator first, Iterator last, Predicate test, const T &newValue)
{
    for (; first != last; ++first)
        if (test(*first))
            *first = newValue;
}

template<typename Iterator, typename OutIterator, typename T>
OutIterator replace_copy(Iterator first, Iterator last, OutIterator out,
                         const T &oldValue, const T &newValue)
{
    for (; first != last; ++first, ++out) {
        if (*first == oldValue) *out = newValue;
        else *out = *first;
    }
    return out;
}

template<typename Iterator, typename OutIterator, typename Predicate, typename T>
OutIterator replace_copy_if(Iterator first, Iterator last, OutIterator out,
                            Predicate test, const T &newValue)
{
    for (; first != last; ++first, ++out) {
        if (test(*first)) *out = newValue;
        else *out = *first;
    }
    return out;
}

// ---- Removing ----
//
// An algorithm only has iterators, so it cannot make a container smaller. What
// remove() does is move the elements that you want to keep to the front. It
// returns where they end, and you erase the leftovers yourself:
//
//     v.erase(remove(v.begin(), v.end(), 3), v.end());

template<typename Iterator, typename Predicate>
Iterator remove_if(Iterator first, Iterator last, Predicate test)
{
    // Everything before the first match can stay where it is.
    first = spectator::find_if(first, last, test);
    if (first == last) return last;

    Iterator keepHere = first;
    for (++first; first != last; ++first) {
        if (!test(*first)) {
            *keepHere = spectator::move(*first);
            ++keepHere;
        }
    }
    return keepHere;
}

template<typename Iterator, typename T>
Iterator remove(Iterator first, Iterator last, const T &value)
{
    first = spectator::find(first, last, value);
    if (first == last) return last;

    Iterator keepHere = first;
    for (++first; first != last; ++first) {
        if (!(*first == value)) {
            *keepHere = spectator::move(*first);
            ++keepHere;
        }
    }
    return keepHere;
}

template<typename Iterator, typename OutIterator, typename T>
OutIterator remove_copy(Iterator first, Iterator last, OutIterator out, const T &value)
{
    for (; first != last; ++first) {
        if (!(*first == value)) {
            *out = *first;
            ++out;
        }
    }
    return out;
}

template<typename Iterator, typename OutIterator, typename Predicate>
OutIterator remove_copy_if(Iterator first, Iterator last, OutIterator out, Predicate test)
{
    for (; first != last; ++first) {
        if (!test(*first)) {
            *out = *first;
            ++out;
        }
    }
    return out;
}

// Keeps only the first of each run of equal elements. Only neighbours are
// compared, so sort first if you want to get rid of all duplicates.
template<typename Iterator, typename Predicate>
Iterator unique(Iterator first, Iterator last, Predicate isEqual)
{
    first = spectator::adjacent_find(first, last, isEqual);
    if (first == last) return last;

    Iterator lastKept = first;
    for (++first; first != last; ++first)
        if (!isEqual(*lastKept, *first))
            *++lastKept = spectator::move(*first);
    return ++lastKept;
}

template<typename Iterator>
Iterator unique(Iterator first, Iterator last)
{ return spectator::unique(first, last, EqualTo()); }

template<typename Iterator, typename OutIterator, typename Predicate>
OutIterator unique_copy(Iterator first, Iterator last, OutIterator out, Predicate isEqual)
{
    if (first == last) return out;

    // We remember the value itself, because neither iterator is guaranteed to
    // let us go back and look at the previous element again.
    typename iterator_traits<Iterator>::value_type lastKept = *first;
    *out = lastKept;
    ++out;
    for (++first; first != last; ++first) {
        if (!isEqual(lastKept, *first)) {
            lastKept = *first;
            *out = lastKept;
            ++out;
        }
    }
    return out;
}

template<typename Iterator, typename OutIterator>
OutIterator unique_copy(Iterator first, Iterator last, OutIterator out)
{ return spectator::unique_copy(first, last, out, EqualTo()); }

// ---- Reversing and rotating ----

template<typename Iterator>
void reverse(Iterator first, Iterator last)
{
    // Swap the two ends, step inwards, and repeat until they meet.
    while (first != last) {
        --last;
        if (first == last) return;
        spectator::iter_swap(first, last);
        ++first;
    }
}

template<typename Iterator, typename OutIterator>
OutIterator reverse_copy(Iterator first, Iterator last, OutIterator out)
{
    for (; first != last; ++out)
        *out = *--last;
    return out;
}

// Turns the range around so that "middle" comes first. In other words, it
// swaps the two blocks [first, middle) and [middle, last). Returns the new
// position of the element that used to be first.
//
//     1 2 3 | 4 5 6 7   becomes   4 5 6 7 | 1 2 3
template<typename Iterator>
Iterator rotate(Iterator first, Iterator middle, Iterator last)
{
    if (first == middle) return last;
    if (middle == last) return first;

    // Swap the elements of the second block, one by one, to the front. What
    // was at the front goes to the place that they came from.
    //
    // "middle" marks where the elements that belong at the front begin. When
    // we get to it, the elements that we swapped away earlier are next.
    Iterator result = last;
    Iterator from = middle;
    while (first != middle) {
        spectator::iter_swap(first, from);
        ++first;
        ++from;

        if (from == last) {
            // The whole second block is at the front now, so the element that
            // was first belongs here. The rest may still need rotating.
            if (result == last) result = first;
            from = middle;
        } else if (first == middle) {
            middle = from;
        }
    }
    return result;
}

template<typename Iterator, typename OutIterator>
OutIterator rotate_copy(Iterator first, Iterator middle, Iterator last, OutIterator out)
{
    out = spectator::copy(middle, last, out);
    return spectator::copy(first, middle, out);
}

} // close namespace spectator

#endif
