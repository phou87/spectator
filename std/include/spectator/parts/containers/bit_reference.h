#ifndef SPECTATOR_BIT_REFERENCE
#define SPECTATOR_BIT_REFERENCE

#include "../basic_types.h"
#include "../iterator/iterator_traits.h"
#include "../type_traits/logic.h"

// Working with single bits, for vector<bool> and bitset.

namespace spectator {

// We store bits in groups, each group being one whole number.
typedef unsigned long long BitWord;

constexpr size_t BITS_PER_WORD = sizeof(BitWord) * 8;

// Acts like a bool&, but refers to one bit of a word.
//
// The mask is a number in which only that bit is a 1. With it, we can get at
// the bit without disturbing the ones around it:
//
//     word & mask     is not 0 if the bit is set
//     word | mask     is the word with the bit set to 1
//     word & ~mask    is the word with the bit set to 0
//     word ^ mask     is the word with the bit flipped
class BitReference {
public:
    BitReference(BitWord *word, size_t bit) noexcept : word_(word), mask_(BitWord(1) << bit) { }
    BitReference(const BitReference &) = default;

    operator bool() const noexcept { return (*word_ & mask_) != 0; }

    BitReference &operator=(bool value) noexcept
    {
        if (value) *word_ |= mask_;
        else *word_ &= ~mask_;
        return *this;
    }

    // Like a real reference, this copies the value, and not the position.
    BitReference &operator=(const BitReference &other) noexcept
    { return *this = static_cast<bool>(other); }

    bool operator~() const noexcept { return !*this; }

    void flip() noexcept { *word_ ^= mask_; }

private:
    BitWord *word_;
    BitWord mask_;
};

// These are taken by value. A BitReference is usually a temporary object, and
// you cannot bind those to the "T &" of the normal swap.
inline void swap(BitReference a, BitReference b) noexcept
{
    bool temporary = a;
    a = static_cast<bool>(b);
    b = temporary;
}

inline void swap(BitReference a, bool &b) noexcept
{
    bool temporary = a;
    a = b;
    b = temporary;
}

inline void swap(bool &a, BitReference b) noexcept
{ swap(b, a); }

// Points to a bit, by remembering where the words start and which bit it is.
template<bool IsConst>
class BitIterator {
private:
    typedef typename conditional<IsConst, const BitWord *, BitWord *>::type WordPointer;

public:
    typedef random_access_iterator_tag iterator_category;
    typedef bool value_type;
    typedef ptrdiff_t difference_type;
    typedef typename conditional<IsConst, bool, BitReference>::type reference;
    typedef BitReference *pointer;

    BitIterator() : words_(nullptr), index_(0) { }
    BitIterator(WordPointer words, size_t index) : words_(words), index_(index) { }

    // You can turn an iterator into a const_iterator, but not the reverse.
    operator BitIterator<true>() const { return BitIterator<true>(words_, index_); }

    reference operator*() const
    { return bitAt(words_ + index_ / BITS_PER_WORD, index_ % BITS_PER_WORD); }

    reference operator[](difference_type n) const { return *(*this + n); }

    BitIterator &operator++() { ++index_; return *this; }
    BitIterator &operator--() { --index_; return *this; }
    BitIterator operator++(int) { BitIterator old = *this; ++index_; return old; }
    BitIterator operator--(int) { BitIterator old = *this; --index_; return old; }

    BitIterator &operator+=(difference_type n) { index_ += n; return *this; }
    BitIterator &operator-=(difference_type n) { index_ -= n; return *this; }

    friend BitIterator operator+(BitIterator it, difference_type n) { return it += n; }
    friend BitIterator operator+(difference_type n, BitIterator it) { return it += n; }
    friend BitIterator operator-(BitIterator it, difference_type n) { return it -= n; }

    size_t index() const { return index_; }

private:
    static BitReference bitAt(BitWord *word, size_t bit) { return BitReference(word, bit); }
    static bool bitAt(const BitWord *word, size_t bit) { return (*word >> bit) & 1; }

    WordPointer words_;
    size_t index_;
};

// Comparing works between const and non-const ones too.

template<bool A, bool B>
ptrdiff_t operator-(const BitIterator<A> &a, const BitIterator<B> &b)
{ return static_cast<ptrdiff_t>(a.index()) - static_cast<ptrdiff_t>(b.index()); }

template<bool A, bool B>
bool operator==(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() == b.index(); }

template<bool A, bool B>
bool operator!=(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() != b.index(); }

template<bool A, bool B>
bool operator<(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() < b.index(); }

template<bool A, bool B>
bool operator>(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() > b.index(); }

template<bool A, bool B>
bool operator<=(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() <= b.index(); }

template<bool A, bool B>
bool operator>=(const BitIterator<A> &a, const BitIterator<B> &b)
{ return a.index() >= b.index(); }

} // close namespace spectator

#endif
