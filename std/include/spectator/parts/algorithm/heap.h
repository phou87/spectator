#ifndef SPECTATOR_HEAP
#define SPECTATOR_HEAP

#include "../functional/comparisons.h"
#include "../iterator/iterator_traits.h"
#include "../utility/move_forward.h"
#include "modifying.h"

// A heap is a way to arrange a range so that the largest element is always at
// the front, and so that adding or removing an element is quick.
//
// Picture the range as a tree. The children of element number i are elements
// number 2i + 1 and 2i + 2, and its parent is element number (i - 1) / 2:
//
//     index:   0  1  2  3  4  5               9
//     value:   9  7  8  3  5  6             /   \              (index 0)
//                                          7     8             (1 and 2)
//                                         / \   /
//                                        3   5 6               (3, 4 and 5)
//
// There is one rule: no child is greater than its parent. Brothers and sisters
// can be in any order, so this is much less work than keeping a range sorted.

namespace spectator {

// Lets the element at "index" rise until its parent is not smaller than it.
template<typename Iterator, typename Distance, typename Compare>
void siftUp(Iterator first, Distance index, Compare &isLess)
{
    while (index > 0) {
        Distance parent = (index - 1) / 2;
        if (!isLess(first[parent], first[index])) return;
        spectator::iter_swap(first + parent, first + index);
        index = parent;
    }
}

// Lets the element at "index" sink until neither of its children is larger.
template<typename Iterator, typename Distance, typename Compare>
void siftDown(Iterator first, Distance length, Distance index, Compare &isLess)
{
    while (true) {
        Distance child = 2 * index + 1;
        if (child >= length) return;   // It has no children.

        // Swap with the larger child, so that the rule also holds between them.
        if (child + 1 < length && isLess(first[child], first[child + 1])) ++child;
        if (!isLess(first[index], first[child])) return;

        spectator::iter_swap(first + index, first + child);
        index = child;
    }
}

// The new element must already be at the end; this moves it to its place.
template<typename Iterator, typename Compare>
void push_heap(Iterator first, Iterator last, Compare isLess)
{
    if (last - first > 1)
        siftUp(first, last - first - 1, isLess);
}

template<typename Iterator>
void push_heap(Iterator first, Iterator last)
{ spectator::push_heap(first, last, LessThan()); }

// Moves the largest element to the end, and makes a heap out of the rest.
template<typename Iterator, typename Compare>
void pop_heap(Iterator first, Iterator last, Compare isLess)
{
    typedef typename iterator_traits<Iterator>::difference_type Distance;
    Distance length = last - first;
    if (length < 2) return;

    // The last element is now at the top, where it is almost certainly too
    // small to be. So let it sink.
    spectator::iter_swap(first, last - 1);
    siftDown(first, length - 1, Distance(0), isLess);
}

template<typename Iterator>
void pop_heap(Iterator first, Iterator last)
{ spectator::pop_heap(first, last, LessThan()); }

// Elements in the second half have no children, so each is a tiny heap already.
// Going backwards from there, each element joins two smaller heaps into one.
template<typename Iterator, typename Compare>
void make_heap(Iterator first, Iterator last, Compare isLess)
{
    typename iterator_traits<Iterator>::difference_type length = last - first;
    typename iterator_traits<Iterator>::difference_type index = length / 2;
    while (index > 0) {
        --index;
        siftDown(first, length, index, isLess);
    }
}

template<typename Iterator>
void make_heap(Iterator first, Iterator last)
{ spectator::make_heap(first, last, LessThan()); }

// Takes out the largest again and again. Each goes just in front of the
// previous one, so the range fills up with sorted elements from the back.
template<typename Iterator, typename Compare>
void sort_heap(Iterator first, Iterator last, Compare isLess)
{
    for (; last - first > 1; --last)
        spectator::pop_heap(first, last, isLess);
}

template<typename Iterator>
void sort_heap(Iterator first, Iterator last)
{ spectator::sort_heap(first, last, LessThan()); }

// Finds the end of the longest part, counting from the front, that is a heap.
template<typename Iterator, typename Compare>
Iterator is_heap_until(Iterator first, Iterator last, Compare isLess)
{
    typename iterator_traits<Iterator>::difference_type length = last - first;
    for (typename iterator_traits<Iterator>::difference_type i = 1; i < length; ++i)
        if (isLess(first[(i - 1) / 2], first[i]))
            return first + i;
    return last;
}

template<typename Iterator>
Iterator is_heap_until(Iterator first, Iterator last)
{ return spectator::is_heap_until(first, last, LessThan()); }

template<typename Iterator, typename Compare>
bool is_heap(Iterator first, Iterator last, Compare isLess)
{ return spectator::is_heap_until(first, last, isLess) == last; }

template<typename Iterator>
bool is_heap(Iterator first, Iterator last)
{ return spectator::is_heap(first, last, LessThan()); }

} // close namespace spectator

#endif
