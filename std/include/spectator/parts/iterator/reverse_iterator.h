#ifndef SPECTATOR_REVERSE_ITERATOR
#define SPECTATOR_REVERSE_ITERATOR

#include "../memory/addressof.h"
#include "iterator_traits.h"

namespace spectator {

// Walks through a sequence backwards, by swapping the meaning of ++ and --.
//
// It holds an ordinary iterator, called the base. One thing is surprising: the
// element you get is the one just BEFORE the base.
//
//     elements:        [ A ][ B ][ C ]
//     base:           ^               ^
//                     rend()          rbegin()  -> gives C
//
// Why? Because end() is one past the last element, but there is no valid
// position "one before the first element". This way, neither end needs one.
template<typename Iterator>
class reverse_iterator {
public:
    typedef Iterator iterator_type;
    typedef typename iterator_traits<Iterator>::iterator_category iterator_category;
    typedef typename iterator_traits<Iterator>::value_type value_type;
    typedef typename iterator_traits<Iterator>::difference_type difference_type;
    typedef typename iterator_traits<Iterator>::pointer pointer;
    typedef typename iterator_traits<Iterator>::reference reference;

    reverse_iterator() : current() { }
    explicit reverse_iterator(Iterator base) : current(base) { }

    template<typename Other>
    reverse_iterator(const reverse_iterator<Other> &other) : current(other.base()) { }

    template<typename Other>
    reverse_iterator &operator=(const reverse_iterator<Other> &other)
    {
        current = other.base();
        return *this;
    }

    Iterator base() const { return current; }

    reference operator*() const
    {
        Iterator before = current;
        --before;
        return *before;
    }

    pointer operator->() const { return spectator::addressof(**this); }

    reverse_iterator &operator++() { --current; return *this; }
    reverse_iterator &operator--() { ++current; return *this; }

    reverse_iterator operator++(int) { reverse_iterator old = *this; --current; return old; }
    reverse_iterator operator--(int) { reverse_iterator old = *this; ++current; return old; }

    reverse_iterator &operator+=(difference_type n) { current -= n; return *this; }
    reverse_iterator &operator-=(difference_type n) { current += n; return *this; }

    reverse_iterator operator+(difference_type n) const { return reverse_iterator(current - n); }
    reverse_iterator operator-(difference_type n) const { return reverse_iterator(current + n); }

    reference operator[](difference_type n) const { return *(*this + n); }

protected:
    // The standard gives this name to it, so that derived classes can use it.
    Iterator current;
};

template<typename A, typename B>
bool operator==(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() == b.base(); }

template<typename A, typename B>
bool operator!=(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() != b.base(); }

// These are the other way around, because we are walking backwards.
template<typename A, typename B>
bool operator<(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() > b.base(); }

template<typename A, typename B>
bool operator>(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() < b.base(); }

template<typename A, typename B>
bool operator<=(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() >= b.base(); }

template<typename A, typename B>
bool operator>=(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
{ return a.base() <= b.base(); }

template<typename A, typename B>
auto operator-(const reverse_iterator<A> &a, const reverse_iterator<B> &b)
-> decltype(b.base() - a.base())
{ return b.base() - a.base(); }

template<typename Iterator>
reverse_iterator<Iterator> operator+(
    typename reverse_iterator<Iterator>::difference_type n, const reverse_iterator<Iterator> &it)
{ return it + n; }

} // close namespace spectator

#endif
