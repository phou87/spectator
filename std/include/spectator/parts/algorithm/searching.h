#ifndef SPECTATOR_SEARCHING
#define SPECTATOR_SEARCHING

#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/moving_iterators.h"
#include "../utility/move_forward.h"
#include "compare_ranges.h"

// Looking at a range without changing it.
//
// By convention, a function that finds nothing returns "last". That is the
// position just past the end, so it can never be a real answer.

namespace spectator {

// ---- Asking about all of the elements ----

template<typename Iterator, typename Predicate>
bool all_of(Iterator first, Iterator last, Predicate test)
{
    for (; first != last; ++first)
        if (!test(*first))
            return false;
    return true;
}

template<typename Iterator, typename Predicate>
bool any_of(Iterator first, Iterator last, Predicate test)
{
    for (; first != last; ++first)
        if (test(*first))
            return true;
    return false;
}

template<typename Iterator, typename Predicate>
bool none_of(Iterator first, Iterator last, Predicate test)
{ return !spectator::any_of(first, last, test); }

// Calls the function on every element. It gives you the function back, in
// case that is an object that has been collecting something along the way.
template<typename Iterator, typename Function>
Function for_each(Iterator first, Iterator last, Function function)
{
    for (; first != last; ++first)
        function(*first);
    return spectator::move(function);
}

template<typename Iterator, typename T>
typename iterator_traits<Iterator>::difference_type
count(Iterator first, Iterator last, const T &value)
{
    typename iterator_traits<Iterator>::difference_type result = 0;
    for (; first != last; ++first)
        if (*first == value)
            ++result;
    return result;
}

template<typename Iterator, typename Predicate>
typename iterator_traits<Iterator>::difference_type
count_if(Iterator first, Iterator last, Predicate test)
{
    typename iterator_traits<Iterator>::difference_type result = 0;
    for (; first != last; ++first)
        if (test(*first))
            ++result;
    return result;
}

// ---- Finding one element ----

template<typename Iterator, typename T>
Iterator find(Iterator first, Iterator last, const T &value)
{
    while (first != last && !(*first == value))
        ++first;
    return first;
}

template<typename Iterator, typename Predicate>
Iterator find_if(Iterator first, Iterator last, Predicate test)
{
    while (first != last && !test(*first))
        ++first;
    return first;
}

template<typename Iterator, typename Predicate>
Iterator find_if_not(Iterator first, Iterator last, Predicate test)
{
    while (first != last && test(*first))
        ++first;
    return first;
}

// Finds the first element that matches any of a set of choices.
template<typename Iterator, typename ChoiceIterator, typename Predicate>
Iterator find_first_of(Iterator first, Iterator last,
                       ChoiceIterator firstChoice, ChoiceIterator lastChoice, Predicate isEqual)
{
    for (; first != last; ++first)
        for (ChoiceIterator choice = firstChoice; choice != lastChoice; ++choice)
            if (isEqual(*first, *choice))
                return first;
    return last;
}

template<typename Iterator, typename ChoiceIterator>
Iterator find_first_of(Iterator first, Iterator last,
                       ChoiceIterator firstChoice, ChoiceIterator lastChoice)
{ return spectator::find_first_of(first, last, firstChoice, lastChoice, EqualTo()); }

// Finds the first element that is followed by one equal to it.
template<typename Iterator, typename Predicate>
Iterator adjacent_find(Iterator first, Iterator last, Predicate isEqual)
{
    if (first == last) return last;

    Iterator following = first;
    for (++following; following != last; ++first, ++following)
        if (isEqual(*first, *following))
            return first;
    return last;
}

template<typename Iterator>
Iterator adjacent_find(Iterator first, Iterator last)
{ return spectator::adjacent_find(first, last, EqualTo()); }

// ---- Finding a range inside another range ----

// Finds the first place where the pattern appears. Try every starting point,
// and from there compare element by element until something is different.
template<typename Iterator, typename PatternIterator, typename Predicate>
Iterator search(Iterator first, Iterator last,
                PatternIterator firstPattern, PatternIterator lastPattern, Predicate isEqual)
{
    for (;; ++first) {
        Iterator it = first;
        PatternIterator pattern = firstPattern;

        while (true) {
            if (pattern == lastPattern) return first;   // All of it matched.
            if (it == last) return last;                // Too little left to match.
            if (!isEqual(*it, *pattern)) break;
            ++it;
            ++pattern;
        }
    }
}

template<typename Iterator, typename PatternIterator>
Iterator search(Iterator first, Iterator last,
                PatternIterator firstPattern, PatternIterator lastPattern)
{ return spectator::search(first, last, firstPattern, lastPattern, EqualTo()); }

// Finds the first place where the value appears this many times in a row.
template<typename Iterator, typename Size, typename T, typename Predicate>
Iterator search_n(Iterator first, Iterator last, Size count, const T &value, Predicate isEqual)
{
    if (count <= 0) return first;

    while (first != last) {
        if (!isEqual(*first, value)) {
            ++first;
            continue;
        }

        // We found one. Is there a long enough run of them?
        Iterator start = first;
        Size found = 0;
        while (first != last && isEqual(*first, value)) {
            ++first;
            ++found;
            if (found == count) return start;
        }
    }
    return last;
}

template<typename Iterator, typename Size, typename T>
Iterator search_n(Iterator first, Iterator last, Size count, const T &value)
{ return spectator::search_n(first, last, count, value, EqualTo()); }

// Finds the last place where the pattern appears, by searching again and
// again until there is nothing more to find.
template<typename Iterator, typename PatternIterator, typename Predicate>
Iterator find_end(Iterator first, Iterator last,
                  PatternIterator firstPattern, PatternIterator lastPattern, Predicate isEqual)
{
    if (firstPattern == lastPattern) return last;

    Iterator result = last;
    while (true) {
        Iterator found = spectator::search(first, last, firstPattern, lastPattern, isEqual);
        if (found == last) return result;
        result = found;
        first = found;
        ++first;
    }
}

template<typename Iterator, typename PatternIterator>
Iterator find_end(Iterator first, Iterator last,
                  PatternIterator firstPattern, PatternIterator lastPattern)
{ return spectator::find_end(first, last, firstPattern, lastPattern, EqualTo()); }

} // close namespace spectator

#endif
