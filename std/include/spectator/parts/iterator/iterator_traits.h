#ifndef SPECTATOR_ITERATOR_TRAITS
#define SPECTATOR_ITERATOR_TRAITS

#include "../basic_types.h"
#include "../type_traits/logic.h"

namespace spectator {

// ---- The kinds of iterator ----
//
// An iterator points at an element of a sequence, and can step to the next
// one. How much more it can do depends on its kind. Each kind can do all that
// the one before it can, and that is exactly what inheritance expresses.
//
// These classes are empty. They are used as labels ("tags"): by writing one
// overload for each tag, a function can use the fastest method that a given
// iterator allows. See advance() for an example.

struct input_iterator_tag { };                                              // Read once, going forward.
struct output_iterator_tag { };                                             // Write once, going forward.
struct forward_iterator_tag : public input_iterator_tag { };                // Can go over it again.
struct bidirectional_iterator_tag : public forward_iterator_tag { };        // Can also step back.
struct random_access_iterator_tag : public bidirectional_iterator_tag { };  // Can jump anywhere.

// ---- iterator_traits ----
//
// Answers questions about an iterator, such as "what is the type of the
// elements?". Most iterators are classes with the answers inside them. But a
// plain pointer is an iterator too, and pointers cannot have member types. So
// everybody asks iterator_traits, which knows about both.

// If the type does not have the answers, then it is not an iterator, and we
// leave iterator_traits empty.
template<typename Iterator, typename = void>
struct IteratorTraitsHelper { };

template<typename Iterator>
struct IteratorTraitsHelper<Iterator, typename VoidType<
    typename Iterator::iterator_category,
    typename Iterator::value_type,
    typename Iterator::difference_type,
    typename Iterator::pointer,
    typename Iterator::reference
>::type> {
    typedef typename Iterator::iterator_category iterator_category;
    typedef typename Iterator::value_type value_type;
    typedef typename Iterator::difference_type difference_type;
    typedef typename Iterator::pointer pointer;
    typedef typename Iterator::reference reference;
};

template<typename Iterator>
struct iterator_traits : public IteratorTraitsHelper<Iterator> { };

template<typename T>
struct iterator_traits<T *> {
    typedef random_access_iterator_tag iterator_category;
    typedef T value_type;
    typedef ptrdiff_t difference_type;
    typedef T *pointer;
    typedef T &reference;
};

template<typename T>
struct iterator_traits<T const *> {
    typedef random_access_iterator_tag iterator_category;
    typedef T value_type;
    typedef ptrdiff_t difference_type;
    typedef T const *pointer;
    typedef T const &reference;
};

// Inherit from this to give your own iterator class its member types.
template<typename Category, typename T, typename Distance = ptrdiff_t,
         typename Pointer = T *, typename Reference = T &>
struct iterator {
    typedef Category iterator_category;
    typedef T value_type;
    typedef Distance difference_type;
    typedef Pointer pointer;
    typedef Reference reference;
};

// Is this type an iterator at all? Containers need to know, because without
// this check vector<int>(5, 1) would match the constructor that takes a pair
// of iterators, instead of the one that means "five ones".
template<typename T, typename = void>
struct IsIterator : public false_type { };

template<typename T>
struct IsIterator<T, typename VoidType<
    typename iterator_traits<T>::iterator_category
>::type> : public true_type { };

} // close namespace spectator

#endif
