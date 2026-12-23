#ifndef SPECTATOR_MOVE_ITERATOR
#define SPECTATOR_MOVE_ITERATOR

#include "../type_traits/reference_modifiers.h"
#include "../utility/move_forward.h"
#include "iterator_traits.h"

namespace spectator {

// Wraps an iterator so that reading an element moves it instead of copying it.
// Any function that copies a range can then be used to move the range.
template<typename Iterator>
class move_iterator {
public:
    typedef Iterator iterator_type;
    typedef typename iterator_traits<Iterator>::iterator_category iterator_category;
    typedef typename iterator_traits<Iterator>::value_type value_type;
    typedef typename iterator_traits<Iterator>::difference_type difference_type;
    typedef Iterator pointer;
    typedef value_type &&reference;

    move_iterator() : current_() { }
    explicit move_iterator(Iterator base) : current_(base) { }

    template<typename Other>
    move_iterator(const move_iterator<Other> &other) : current_(other.base()) { }

    template<typename Other>
    move_iterator &operator=(const move_iterator<Other> &other)
    {
        current_ = other.base();
        return *this;
    }

    Iterator base() const { return current_; }

    // This is the only interesting line.
    reference operator*() const { return spectator::move(*current_); }

    pointer operator->() const { return current_; }

    move_iterator &operator++() { ++current_; return *this; }
    move_iterator &operator--() { --current_; return *this; }

    move_iterator operator++(int) { move_iterator old = *this; ++current_; return old; }
    move_iterator operator--(int) { move_iterator old = *this; --current_; return old; }

    move_iterator &operator+=(difference_type n) { current_ += n; return *this; }
    move_iterator &operator-=(difference_type n) { current_ -= n; return *this; }

    move_iterator operator+(difference_type n) const { return move_iterator(current_ + n); }
    move_iterator operator-(difference_type n) const { return move_iterator(current_ - n); }

    reference operator[](difference_type n) const { return spectator::move(current_[n]); }

private:
    Iterator current_;
};

template<typename A, typename B>
bool operator==(const move_iterator<A> &a, const move_iterator<B> &b)
{ return a.base() == b.base(); }

template<typename A, typename B>
bool operator!=(const move_iterator<A> &a, const move_iterator<B> &b)
{ return !(a == b); }

template<typename A, typename B>
bool operator<(const move_iterator<A> &a, const move_iterator<B> &b)
{ return a.base() < b.base(); }

template<typename A, typename B>
bool operator>(const move_iterator<A> &a, const move_iterator<B> &b)
{ return b < a; }

template<typename A, typename B>
bool operator<=(const move_iterator<A> &a, const move_iterator<B> &b)
{ return !(b < a); }

template<typename A, typename B>
bool operator>=(const move_iterator<A> &a, const move_iterator<B> &b)
{ return !(a < b); }

template<typename A, typename B>
auto operator-(const move_iterator<A> &a, const move_iterator<B> &b)
-> decltype(a.base() - b.base())
{ return a.base() - b.base(); }

template<typename Iterator>
move_iterator<Iterator> operator+(
    typename move_iterator<Iterator>::difference_type n, const move_iterator<Iterator> &it)
{ return it + n; }

template<typename Iterator>
move_iterator<Iterator> make_move_iterator(Iterator it)
{ return move_iterator<Iterator>(it); }

} // close namespace spectator

#endif
