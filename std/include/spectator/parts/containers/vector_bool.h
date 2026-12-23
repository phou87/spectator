#ifndef SPECTATOR_VECTOR_BOOL
#define SPECTATOR_VECTOR_BOOL

#include "../../vector"
#include "../functional/hash.h"
#include "bit_reference.h"

// vector<bool> is a special case. A bool only needs one bit, but it normally
// takes up a whole byte. So vector<bool> packs its values together in big
// whole numbers called words, with 64 bools in each.
//
// The price is that you cannot have a bool& to an element, because no address
// points to a single bit. Instead, v[3] gives you a small object that acts
// like a bool&. Many people think that this specialization was a mistake, but
// it is part of the standard.

namespace spectator {

template<typename Alloc>
class vector<bool, Alloc> {
private:
    typedef typename allocator_traits<Alloc>::template rebind_alloc<BitWord> WordAlloc;

public:
    typedef bool value_type;
    typedef Alloc allocator_type;
    typedef size_t size_type;
    typedef ptrdiff_t difference_type;
    typedef BitReference reference;
    typedef bool const_reference;
    typedef BitIterator<false> iterator;
    typedef BitIterator<true> const_iterator;
    typedef iterator pointer;
    typedef const_iterator const_pointer;
    typedef spectator::reverse_iterator<iterator> reverse_iterator;
    typedef spectator::reverse_iterator<const_iterator> const_reverse_iterator;

    // ---- Creating and assigning ----

    vector() : words_(), size_(0) { }

    explicit vector(const Alloc &alloc) : words_(WordAlloc(alloc)), size_(0) { }

    explicit vector(size_type count, bool value = false, const Alloc &alloc = Alloc())
        : vector(alloc)
    { resize(count, value); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    vector(InputIterator first, InputIterator last, const Alloc &alloc = Alloc()) : vector(alloc)
    { insert(end(), first, last); }

    vector(initializer_list<bool> values, const Alloc &alloc = Alloc()) : vector(alloc)
    { insert(end(), values.begin(), values.end()); }

    vector(const vector &) = default;
    vector(const vector &other, const Alloc &alloc)
        : words_(other.words_, WordAlloc(alloc)), size_(other.size_) { }

    vector(vector &&other) noexcept
        : words_(spectator::move(other.words_)), size_(other.size_)
    { other.size_ = 0; }

    vector(vector &&other, const Alloc &alloc)
        : words_(spectator::move(other.words_), WordAlloc(alloc)), size_(other.size_)
    { other.clear(); }

    vector &operator=(const vector &) = default;

    vector &operator=(vector &&other)
    {
        if (this == &other) return *this;
        words_ = spectator::move(other.words_);
        size_ = other.size_;
        other.clear();
        return *this;
    }

    vector &operator=(initializer_list<bool> values)
    {
        assign(values);
        return *this;
    }

    void assign(size_type count, bool value)
    {
        clear();
        resize(count, value);
    }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    void assign(InputIterator first, InputIterator last)
    {
        clear();
        insert(end(), first, last);
    }

    void assign(initializer_list<bool> values)
    { assign(values.begin(), values.end()); }

    allocator_type get_allocator() const noexcept { return Alloc(words_.get_allocator()); }

    // ---- Iterators ----

    iterator begin() noexcept { return iterator(words_.data(), 0); }
    iterator end() noexcept { return iterator(words_.data(), size_); }
    const_iterator begin() const noexcept { return const_iterator(words_.data(), 0); }
    const_iterator end() const noexcept { return const_iterator(words_.data(), size_); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    const_reverse_iterator crbegin() const noexcept { return rbegin(); }
    const_reverse_iterator crend() const noexcept { return rend(); }

    // ---- Size ----

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return words_.capacity() * BITS_PER_WORD; }
    size_type max_size() const noexcept { return numeric_limits<difference_type>::max(); }
    bool empty() const noexcept { return size_ == 0; }

    void reserve(size_type capacity)
    {
        if (capacity > max_size()) throwLengthError("vector<bool>: too many elements");
        words_.reserve(wordsNeededFor(capacity));
    }

    void shrink_to_fit() { words_.shrink_to_fit(); }

    void resize(size_type count, bool value = false)
    {
        if (count > max_size()) throwLengthError("vector<bool>: too many elements");
        const size_type oldSize = size_;
        words_.resize(wordsNeededFor(count));
        size_ = count;
        for (size_type i = oldSize; i < count; ++i)
            (*this)[i] = value;
    }

    // ---- Looking at elements ----

    reference operator[](size_type index) { return begin()[index]; }
    const_reference operator[](size_type index) const { return begin()[index]; }

    reference at(size_type index)
    {
        if (index >= size_) throwOutOfRange("vector::at: there is no element with this index");
        return (*this)[index];
    }

    const_reference at(size_type index) const
    {
        if (index >= size_) throwOutOfRange("vector::at: there is no element with this index");
        return (*this)[index];
    }

    reference front() { return (*this)[0]; }
    const_reference front() const { return (*this)[0]; }
    reference back() { return (*this)[size_ - 1]; }
    const_reference back() const { return (*this)[size_ - 1]; }

    // ---- Changing ----

    void push_back(bool value)
    {
        if (size_ == words_.size() * BITS_PER_WORD) words_.push_back(0);
        ++size_;
        back() = value;
    }

    void pop_back() { resize(size_ - 1); }

    // As in the normal vector: add at the end, and then rotate into place.

    iterator insert(const_iterator position, bool value)
    { return insert(position, size_type(1), value); }

    iterator insert(const_iterator position, size_type count, bool value)
    {
        const size_type index = position - begin();
        const size_type oldSize = size_;
        resize(size_ + count, value);
        spectator::rotate(begin() + index, begin() + oldSize, end());
        return begin() + index;
    }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    iterator insert(const_iterator position, InputIterator first, InputIterator last)
    {
        const size_type index = position - begin();
        const size_type oldSize = size_;
        for (; first != last; ++first)
            push_back(*first);
        spectator::rotate(begin() + index, begin() + oldSize, end());
        return begin() + index;
    }

    iterator insert(const_iterator position, initializer_list<bool> values)
    { return insert(position, values.begin(), values.end()); }

    iterator erase(const_iterator position)
    { return erase(position, position + 1); }

    iterator erase(const_iterator first, const_iterator last)
    {
        const size_type index = first - begin();
        const size_type count = last - first;
        spectator::copy(last, cend(), begin() + index);
        resize(size_ - count);
        return begin() + index;
    }

    void clear() noexcept
    {
        words_.clear();
        size_ = 0;
    }

    // Turns every true into false, and the other way around.
    void flip() noexcept
    {
        for (BitWord &word : words_)
            word = ~word;
    }

    void swap(vector &other)
    {
        words_.swap(other.words_);
        spectator::swap(size_, other.size_);
    }

    static void swap(reference a, reference b) noexcept
    { spectator::swap(a, b); }

private:
    // Rounds up, because even a single bit needs a whole word.
    static size_type wordsNeededFor(size_type bits)
    { return (bits + BITS_PER_WORD - 1) / BITS_PER_WORD; }

    vector<BitWord, WordAlloc> words_;
    size_type size_;
};

template<typename Alloc>
struct hash<vector<bool, Alloc>> {
    typedef vector<bool, Alloc> argument_type;
    typedef size_t result_type;

    size_t operator()(const vector<bool, Alloc> &values) const
    {
        size_t result = values.size();
        for (bool value : values)
            result = combineHashes(result, value);
        return result;
    }
};

} // close namespace spectator

#endif
