#ifndef SPECTATOR_BASIC_STRING
#define SPECTATOR_BASIC_STRING

#include "../../initializer_list"
#include "../basic_types.h"
#include "../functional/hash.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/reverse_iterator.h"
#include "../memory/allocator.h"
#include "../memory/allocator_traits.h"
#include "../throw_errors.h"
#include "../type_traits/logic.h"
#include "../type_traits/type_relationships.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"
#include "char_traits.h"

namespace spectator {

// You normally use this under the name "string", which is short for
// basic_string<char>.
//
// Most strings in a program are short, and getting memory takes time. So the
// string object has a small array inside of it. Text that fits is stored in
// there, and only longer text goes in a separate block of memory. This is the
// "small string optimization". Either way, data_ points to the text:
//
//     short text:   data_ --> small_ (inside the object itself)
//     long text:    data_ --> a block that we got from the allocator
//
// After the text there is always one more character, with value 0. It does not
// count for the size. It is there because C functions expect it.
template<typename Char, typename Traits = char_traits<Char>, typename Alloc = allocator<Char>>
class basic_string {
private:
    typedef allocator_traits<Alloc> AllocTraits;

    static_assert(is_same<typename AllocTraits::pointer, Char *>::value,
        "Spectator's containers only support allocators that use ordinary pointers");

public:
    typedef Traits traits_type;
    typedef Char value_type;
    typedef Alloc allocator_type;
    typedef typename AllocTraits::size_type size_type;
    typedef typename AllocTraits::difference_type difference_type;
    typedef Char &reference;
    typedef const Char &const_reference;
    typedef Char *pointer;
    typedef const Char *const_pointer;
    typedef Char *iterator;
    typedef const Char *const_iterator;
    typedef spectator::reverse_iterator<iterator> reverse_iterator;
    typedef spectator::reverse_iterator<const_iterator> const_reverse_iterator;

    // The largest possible number. It means "not found" when a function
    // returns it, and "until the end" when you pass it as a count.
    static constexpr size_type npos = static_cast<size_type>(-1);

    // ---- Creating ----

    basic_string() : basic_string(Alloc()) { }

    explicit basic_string(const Alloc &alloc)
        : alloc_(alloc), data_(small_), size_(0), capacity_(SMALL_CAPACITY)
    { small_[0] = Char(); }

    basic_string(const Char *text, const Alloc &alloc = Alloc()) : basic_string(alloc)
    { append(text); }

    basic_string(const Char *text, size_type count, const Alloc &alloc = Alloc())
        : basic_string(alloc)
    { append(text, count); }

    basic_string(size_type count, Char c, const Alloc &alloc = Alloc()) : basic_string(alloc)
    { append(count, c); }

    basic_string(const basic_string &other, size_type start, size_type count = npos,
                 const Alloc &alloc = Alloc()) : basic_string(alloc)
    { append(other, start, count); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string(InputIterator first, InputIterator last, const Alloc &alloc = Alloc())
        : basic_string(alloc)
    { append(first, last); }

    basic_string(initializer_list<Char> list, const Alloc &alloc = Alloc()) : basic_string(alloc)
    { append(list); }

    basic_string(const basic_string &other)
        : basic_string(AllocTraits::select_on_container_copy_construction(other.alloc_))
    { append(other); }

    basic_string(const basic_string &other, const Alloc &alloc) : basic_string(alloc)
    { append(other); }

    basic_string(basic_string &&other) noexcept : basic_string(spectator::move(other.alloc_))
    { takeTextFrom(other); }

    basic_string(basic_string &&other, const Alloc &alloc) : basic_string(alloc)
    {
        if (alloc_ == other.alloc_) {
            takeTextFrom(other);
        } else {
            append(other);
            other.clear();
        }
    }

    ~basic_string() { releaseMemory(); }

    // ---- Assigning ----

    basic_string &operator=(const basic_string &other)
    {
        if (this == &other) return *this;

        typedef typename AllocTraits::propagate_on_container_copy_assignment Propagate;
        if (Propagate::value && !(alloc_ == other.alloc_)) releaseMemory();
        copyAllocator(alloc_, other.alloc_, Propagate());
        return assign(other.data_, other.size_);
    }

    basic_string &operator=(basic_string &&other)
    noexcept(AllocTraits::propagate_on_container_move_assignment::value)
    {
        if (this == &other) return *this;

        typedef typename AllocTraits::propagate_on_container_move_assignment Propagate;
        if (!Propagate::value && !(alloc_ == other.alloc_)) {
            // The other block belongs to a different allocator, so we cannot
            // take it over. We have to copy the text.
            assign(other.data_, other.size_);
            other.clear();
            return *this;
        }

        releaseMemory();
        moveAllocator(alloc_, other.alloc_, Propagate());
        takeTextFrom(other);
        return *this;
    }

    basic_string &operator=(const Char *text) { return assign(text); }
    basic_string &operator=(Char c) { return assign(1, c); }
    basic_string &operator=(initializer_list<Char> list) { return assign(list); }

    basic_string &assign(const basic_string &other)
    { return *this = other; }

    basic_string &assign(basic_string &&other)
    { return *this = spectator::move(other); }

    basic_string &assign(const basic_string &other, size_type start, size_type count)
    { return replace(0, size_, other, start, count); }

    basic_string &assign(const Char *text, size_type count)
    { return replace(0, size_, text, count); }

    basic_string &assign(const Char *text)
    { return replace(0, size_, text); }

    basic_string &assign(size_type count, Char c)
    { return replace(0, size_, count, c); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string &assign(InputIterator first, InputIterator last)
    { return replace(begin(), end(), first, last); }

    basic_string &assign(initializer_list<Char> list)
    { return assign(list.begin(), list.size()); }

    allocator_type get_allocator() const noexcept { return alloc_; }

    // ---- Iterators ----

    iterator begin() noexcept { return data_; }
    iterator end() noexcept { return data_ + size_; }
    const_iterator begin() const noexcept { return data_; }
    const_iterator end() const noexcept { return data_ + size_; }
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
    size_type length() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    size_type max_size() const noexcept { return AllocTraits::max_size(alloc_) - 1; }
    bool empty() const noexcept { return size_ == 0; }

    void resize(size_type count, Char c = Char())
    {
        if (count > size_) append(count - size_, c);
        else setSize(count);
    }

    // Makes sure there is room for this many characters. Asking for less than
    // there is now means that you want the string to use less memory.
    void reserve(size_type capacity = 0)
    {
        if (capacity > max_size()) throwLengthError("string: too many characters");
        if (capacity < size_) capacity = size_;

        if (capacity <= SMALL_CAPACITY) {
            if (!isSmall()) moveIntoObject();
        } else if (capacity != capacity_) {
            changeCapacity(capacity);
        }
    }

    void shrink_to_fit() { reserve(); }
    void clear() noexcept { setSize(0); }

    // ---- Looking at characters ----

    // Here, str[str.size()] is allowed. It gives you the 0 at the end.
    reference operator[](size_type index) { return data_[index]; }
    const_reference operator[](size_type index) const { return data_[index]; }

    reference at(size_type index)
    {
        if (index >= size_) throwOutOfRange("string::at: there is no character with this index");
        return data_[index];
    }

    const_reference at(size_type index) const
    {
        if (index >= size_) throwOutOfRange("string::at: there is no character with this index");
        return data_[index];
    }

    reference front() { return data_[0]; }
    const_reference front() const { return data_[0]; }
    reference back() { return data_[size_ - 1]; }
    const_reference back() const { return data_[size_ - 1]; }

    // The text as a C-style string, for functions that want one.
    const Char *c_str() const noexcept { return data_; }
    const Char *data() const noexcept { return data_; }

    basic_string substr(size_type start = 0, size_type count = npos) const
    {
        checkPosition(start);
        return basic_string(data_ + start, limitCount(start, count));
    }

    // Copies characters to an array. It does not put a 0 at the end!
    size_type copy(Char *to, size_type count, size_type start = 0) const
    {
        checkPosition(start);
        count = limitCount(start, count);
        Traits::copy(to, data_ + start, count);
        return count;
    }

    // ---- Changing: they all lead to one function ----
    //
    // append() is replacing nothing at the end of the string by some text, and
    // insert() is replacing nothing somewhere in the middle. So we only need
    // to write replace(), and everything else can use that.

    // Replaces "oldCount" characters, starting at "start", by this text.
    basic_string &replace(size_type start, size_type oldCount,
                          const Char *text, size_type count)
    {
        // The text might be a part of this very string, as in s.append(s). It
        // would then change while we were still using it. So make a copy.
        if (data_ <= text && text < data_ + size_) {
            basic_string copy(text, count, alloc_);
            return replace(start, oldCount, copy.data_, count);
        }

        Traits::copy(makeGap(start, oldCount, count), text, count);
        return *this;
    }

    basic_string &replace(size_type start, size_type oldCount, size_type count, Char c)
    {
        Traits::assign(makeGap(start, oldCount, count), count, c);
        return *this;
    }

    basic_string &replace(size_type start, size_type oldCount, const Char *text)
    { return replace(start, oldCount, text, Traits::length(text)); }

    basic_string &replace(size_type start, size_type oldCount, const basic_string &other)
    { return replace(start, oldCount, other.data_, other.size_); }

    basic_string &replace(size_type start, size_type oldCount, const basic_string &other,
                          size_type otherStart, size_type count)
    {
        other.checkPosition(otherStart);
        return replace(start, oldCount, other.data_ + otherStart,
                       other.limitCount(otherStart, count));
    }

    // The same, but with iterators to say what to replace.

    basic_string &replace(const_iterator first, const_iterator last,
                          const Char *text, size_type count)
    { return replace(first - begin(), last - first, text, count); }

    basic_string &replace(const_iterator first, const_iterator last, const Char *text)
    { return replace(first - begin(), last - first, text); }

    basic_string &replace(const_iterator first, const_iterator last, const basic_string &other)
    { return replace(first - begin(), last - first, other); }

    basic_string &replace(const_iterator first, const_iterator last, size_type count, Char c)
    { return replace(first - begin(), last - first, count, c); }

    basic_string &replace(const_iterator first, const_iterator last, initializer_list<Char> list)
    { return replace(first - begin(), last - first, list.begin(), list.size()); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string &replace(const_iterator first, const_iterator last,
                          InputIterator newFirst, InputIterator newLast)
    {
        // Collect the characters first. We then know how many there are, and
        // it does not matter if they come from this string.
        basic_string text(alloc_);
        for (; newFirst != newLast; ++newFirst)
            text.push_back(*newFirst);
        return replace(first, last, text);
    }

    // ---- Adding at the end ----

    void push_back(Char c)
    {
        if (size_ == capacity_) makeRoomFor(size_ + 1);
        data_[size_] = c;
        setSize(size_ + 1);
    }

    void pop_back() { setSize(size_ - 1); }

    basic_string &append(const Char *text, size_type count)
    { return replace(size_, 0, text, count); }

    basic_string &append(const Char *text)
    { return replace(size_, 0, text); }

    basic_string &append(const basic_string &other)
    { return replace(size_, 0, other); }

    basic_string &append(const basic_string &other, size_type start, size_type count)
    { return replace(size_, 0, other, start, count); }

    basic_string &append(size_type count, Char c)
    { return replace(size_, 0, count, c); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string &append(InputIterator first, InputIterator last)
    { return replace(end(), end(), first, last); }

    basic_string &append(initializer_list<Char> list)
    { return append(list.begin(), list.size()); }

    basic_string &operator+=(const basic_string &other) { return append(other); }
    basic_string &operator+=(const Char *text) { return append(text); }
    basic_string &operator+=(initializer_list<Char> list) { return append(list); }

    basic_string &operator+=(Char c)
    {
        push_back(c);
        return *this;
    }

    // ---- Adding in the middle ----

    basic_string &insert(size_type start, const Char *text, size_type count)
    { return replace(start, 0, text, count); }

    basic_string &insert(size_type start, const Char *text)
    { return replace(start, 0, text); }

    basic_string &insert(size_type start, const basic_string &other)
    { return replace(start, 0, other); }

    basic_string &insert(size_type start, const basic_string &other,
                         size_type otherStart, size_type count)
    { return replace(start, 0, other, otherStart, count); }

    basic_string &insert(size_type start, size_type count, Char c)
    { return replace(start, 0, count, c); }

    iterator insert(const_iterator position, Char c)
    { return insert(position, size_type(1), c); }

    iterator insert(const_iterator position, size_type count, Char c)
    {
        const size_type start = position - begin();
        replace(start, 0, count, c);
        return begin() + start;
    }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    iterator insert(const_iterator position, InputIterator first, InputIterator last)
    {
        const size_type start = position - begin();
        replace(position, position, first, last);
        return begin() + start;
    }

    iterator insert(const_iterator position, initializer_list<Char> list)
    { return insert(position, list.begin(), list.end()); }

    // ---- Removing ----

    basic_string &erase(size_type start = 0, size_type count = npos)
    {
        makeGap(start, count, 0);
        return *this;
    }

    iterator erase(const_iterator position)
    { return erase(position, position + 1); }

    iterator erase(const_iterator first, const_iterator last)
    {
        const size_type start = first - begin();
        erase(start, last - first);
        return begin() + start;
    }

    void swap(basic_string &other)
    {
        if (this == &other) return;

        swapAllocators(alloc_, other.alloc_,
                       typename AllocTraits::propagate_on_container_swap());

        // The allocators are the same now, or else this is not allowed. So
        // for the "temporary" string it does not matter which one we use.
        basic_string temporary(alloc_);
        temporary.takeTextFrom(*this);
        takeTextFrom(other);
        other.takeTextFrom(temporary);
    }

    // ---- Searching ----
    //
    // All of these return an index, or npos if there is nothing to find.

    // The first place, from "start" onwards, where this text appears.
    size_type find(const Char *text, size_type start, size_type count) const
    {
        for (size_type i = start; i <= size_ && count <= size_ - i; ++i)
            if (Traits::compare(data_ + i, text, count) == 0)
                return i;
        return npos;
    }

    size_type find(const Char *text, size_type start = 0) const
    { return find(text, start, Traits::length(text)); }

    size_type find(const basic_string &text, size_type start = 0) const noexcept
    { return find(text.data_, start, text.size_); }

    size_type find(Char c, size_type start = 0) const noexcept
    { return find(&c, start, 1); }

    // The last place, up to and including "start", where this text appears.
    size_type rfind(const Char *text, size_type start, size_type count) const
    {
        if (count > size_) return npos;
        if (start > size_ - count) start = size_ - count;

        // An index cannot go below 0, so we count with one more than it.
        for (size_type i = start + 1; i > 0; --i)
            if (Traits::compare(data_ + i - 1, text, count) == 0)
                return i - 1;
        return npos;
    }

    size_type rfind(const Char *text, size_type start = npos) const
    { return rfind(text, start, Traits::length(text)); }

    size_type rfind(const basic_string &text, size_type start = npos) const noexcept
    { return rfind(text.data_, start, text.size_); }

    size_type rfind(Char c, size_type start = npos) const noexcept
    { return rfind(&c, start, 1); }

    // The first character that is one of these.
    size_type find_first_of(const Char *choices, size_type start, size_type count) const
    { return findForward(choices, start, count, true); }

    size_type find_first_of(const Char *choices, size_type start = 0) const
    { return find_first_of(choices, start, Traits::length(choices)); }

    size_type find_first_of(const basic_string &choices, size_type start = 0) const noexcept
    { return find_first_of(choices.data_, start, choices.size_); }

    size_type find_first_of(Char c, size_type start = 0) const noexcept
    { return find_first_of(&c, start, 1); }

    // The first character that is not one of these.
    size_type find_first_not_of(const Char *choices, size_type start, size_type count) const
    { return findForward(choices, start, count, false); }

    size_type find_first_not_of(const Char *choices, size_type start = 0) const
    { return find_first_not_of(choices, start, Traits::length(choices)); }

    size_type find_first_not_of(const basic_string &choices, size_type start = 0) const noexcept
    { return find_first_not_of(choices.data_, start, choices.size_); }

    size_type find_first_not_of(Char c, size_type start = 0) const noexcept
    { return find_first_not_of(&c, start, 1); }

    // The last character that is one of these.
    size_type find_last_of(const Char *choices, size_type start, size_type count) const
    { return findBackward(choices, start, count, true); }

    size_type find_last_of(const Char *choices, size_type start = npos) const
    { return find_last_of(choices, start, Traits::length(choices)); }

    size_type find_last_of(const basic_string &choices, size_type start = npos) const noexcept
    { return find_last_of(choices.data_, start, choices.size_); }

    size_type find_last_of(Char c, size_type start = npos) const noexcept
    { return find_last_of(&c, start, 1); }

    // The last character that is not one of these.
    size_type find_last_not_of(const Char *choices, size_type start, size_type count) const
    { return findBackward(choices, start, count, false); }

    size_type find_last_not_of(const Char *choices, size_type start = npos) const
    { return find_last_not_of(choices, start, Traits::length(choices)); }

    size_type find_last_not_of(const basic_string &choices, size_type start = npos) const noexcept
    { return find_last_not_of(choices.data_, start, choices.size_); }

    size_type find_last_not_of(Char c, size_type start = npos) const noexcept
    { return find_last_not_of(&c, start, 1); }

    // ---- Comparing ----
    //
    // Returns less than 0 if this string comes first in the dictionary, more
    // than 0 if the other text comes first, and 0 if they are equal.

    int compare(size_type start, size_type count, const Char *text, size_type textCount) const
    {
        checkPosition(start);
        count = limitCount(start, count);

        int result = Traits::compare(data_ + start, text, count < textCount ? count : textCount);
        if (result != 0) return result;

        // One is the beginning of the other. Then the shorter one goes first.
        if (count < textCount) return -1;
        if (count > textCount) return 1;
        return 0;
    }

    int compare(const basic_string &other) const noexcept
    { return compare(0, size_, other.data_, other.size_); }

    int compare(size_type start, size_type count, const basic_string &other) const
    { return compare(start, count, other.data_, other.size_); }

    int compare(size_type start, size_type count, const basic_string &other,
                size_type otherStart, size_type otherCount) const
    {
        other.checkPosition(otherStart);
        return compare(start, count, other.data_ + otherStart,
                       other.limitCount(otherStart, otherCount));
    }

    int compare(const Char *text) const
    { return compare(0, size_, text, Traits::length(text)); }

    int compare(size_type start, size_type count, const Char *text) const
    { return compare(start, count, text, Traits::length(text)); }

private:
    // The object has room for 16 bytes of text, including the 0 at the end.
    static constexpr size_type SMALL_CAPACITY = sizeof(Char) < 8 ? 16 / sizeof(Char) - 1 : 1;

    bool isSmall() const noexcept { return data_ == small_; }

    // Everything that changes the size goes through here, so that the 0 at
    // the end is always in the right place.
    void setSize(size_type size) noexcept
    {
        size_ = size;
        data_[size] = Char();
    }

    void checkPosition(size_type start) const
    { if (start > size_) throwOutOfRange("string: this position is past the end"); }

    // How many characters can we really use, if someone asks for "count"?
    size_type limitCount(size_type start, size_type count) const noexcept
    { return count < size_ - start ? count : size_ - start; }

    // Goes back to being an empty string that uses no extra memory.
    void releaseMemory() noexcept
    {
        if (!isSmall()) AllocTraits::deallocate(alloc_, data_, capacity_ + 1);
        data_ = small_;
        capacity_ = SMALL_CAPACITY;
        setSize(0);
    }

    // This string must be empty, and use no extra memory.
    void takeTextFrom(basic_string &other) noexcept
    {
        if (other.isSmall()) {
            Traits::copy(small_, other.small_, other.size_);
        } else {
            data_ = other.data_;
            capacity_ = other.capacity_;
            other.data_ = other.small_;
            other.capacity_ = SMALL_CAPACITY;
        }
        setSize(other.size_);
        other.setSize(0);
    }

    // Moves the text to a new block that has room for this many characters.
    void changeCapacity(size_type capacity)
    {
        Char *newData = AllocTraits::allocate(alloc_, capacity + 1);
        Traits::copy(newData, data_, size_ + 1);   // The + 1 is for the 0 at the end.
        if (!isSmall()) AllocTraits::deallocate(alloc_, data_, capacity_ + 1);
        data_ = newData;
        capacity_ = capacity;
    }

    void moveIntoObject() noexcept
    {
        Char *oldData = data_;
        Traits::copy(small_, oldData, size_ + 1);
        AllocTraits::deallocate(alloc_, oldData, capacity_ + 1);
        data_ = small_;
        capacity_ = SMALL_CAPACITY;
    }

    // Makes sure that a string of this size fits. As in vector, we at least
    // double the capacity, so that this does not have to happen often.
    void makeRoomFor(size_type size)
    {
        if (size <= capacity_) return;
        if (capacity_ > max_size() / 2) changeCapacity(max_size());
        else changeCapacity(size < 2 * capacity_ ? 2 * capacity_ : size);
    }

    // Changes the "oldCount" characters at "start" into a gap of "newCount"
    // characters, by moving the text that comes after it. Returns the gap,
    // which you then have to fill.
    Char *makeGap(size_type start, size_type oldCount, size_type newCount)
    {
        checkPosition(start);
        oldCount = limitCount(start, oldCount);
        if (newCount > max_size() - (size_ - oldCount))
            throwLengthError("string: too many characters");

        const size_type newSize = size_ - oldCount + newCount;
        makeRoomFor(newSize);
        Traits::move(data_ + start + newCount, data_ + start + oldCount,
                     size_ - start - oldCount);
        setSize(newSize);
        return data_ + start;
    }

    // Finds the first character for which "is it one of the choices?" has the
    // answer that we want.
    size_type findForward(const Char *choices, size_type start, size_type count,
                          bool wanted) const
    {
        for (size_type i = start; i < size_; ++i)
            if ((Traits::find(choices, count, data_[i]) != nullptr) == wanted)
                return i;
        return npos;
    }

    size_type findBackward(const Char *choices, size_type start, size_type count,
                           bool wanted) const
    {
        for (size_type i = start < size_ ? start + 1 : size_; i > 0; --i)
            if ((Traits::find(choices, count, data_[i - 1]) != nullptr) == wanted)
                return i - 1;
        return npos;
    }

    Alloc alloc_;
    Char *data_;
    size_type size_;
    size_type capacity_;   // Not counting the 0 at the end.
    Char small_[SMALL_CAPACITY + 1];
};

template<typename Char, typename Traits, typename Alloc>
constexpr typename basic_string<Char, Traits, Alloc>::size_type
basic_string<Char, Traits, Alloc>::npos;

template<typename Char, typename Traits, typename Alloc>
constexpr typename basic_string<Char, Traits, Alloc>::size_type
basic_string<Char, Traits, Alloc>::SMALL_CAPACITY;

typedef basic_string<char> string;
typedef basic_string<wchar_t> wstring;
typedef basic_string<char16_t> u16string;
typedef basic_string<char32_t> u32string;

template<typename Char, typename Traits, typename Alloc>
void swap(basic_string<Char, Traits, Alloc> &a, basic_string<Char, Traits, Alloc> &b)
{ a.swap(b); }

// ---- Gluing strings together ----

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{
    basic_string<Char, Traits, Alloc> result(a);
    result.append(b);
    return result;
}

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    const basic_string<Char, Traits, Alloc> &a, const Char *b)
{
    basic_string<Char, Traits, Alloc> result(a);
    result.append(b);
    return result;
}

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    const Char *a, const basic_string<Char, Traits, Alloc> &b)
{
    basic_string<Char, Traits, Alloc> result(a);
    result.append(b);
    return result;
}

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(const basic_string<Char, Traits, Alloc> &a, Char b)
{
    basic_string<Char, Traits, Alloc> result(a);
    result.push_back(b);
    return result;
}

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(Char a, const basic_string<Char, Traits, Alloc> &b)
{
    basic_string<Char, Traits, Alloc> result(1, a);
    result.append(b);
    return result;
}

// In "a + b + c", the result of "a + b" is a temporary string that nobody else
// needs. So we can add c to that one, instead of making yet another copy.

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    basic_string<Char, Traits, Alloc> &&a, const basic_string<Char, Traits, Alloc> &b)
{ return spectator::move(a.append(b)); }

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    const basic_string<Char, Traits, Alloc> &a, basic_string<Char, Traits, Alloc> &&b)
{ return spectator::move(b.insert(0, a)); }

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(
    basic_string<Char, Traits, Alloc> &&a, basic_string<Char, Traits, Alloc> &&b)
{ return spectator::move(a.append(b)); }

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(basic_string<Char, Traits, Alloc> &&a, const Char *b)
{ return spectator::move(a.append(b)); }

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(const Char *a, basic_string<Char, Traits, Alloc> &&b)
{ return spectator::move(b.insert(0, a)); }

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(basic_string<Char, Traits, Alloc> &&a, Char b)
{
    a.push_back(b);
    return spectator::move(a);
}

template<typename Char, typename Traits, typename Alloc>
basic_string<Char, Traits, Alloc> operator+(Char a, basic_string<Char, Traits, Alloc> &&b)
{
    b.insert(b.begin(), a);
    return spectator::move(b);
}

// ---- Comparing: with another string, or with a C-style string ----

template<typename Char, typename Traits, typename Alloc>
bool operator==(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) == 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator!=(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) != 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) < 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) > 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<=(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) <= 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>=(const basic_string<Char, Traits, Alloc> &a, const basic_string<Char, Traits, Alloc> &b)
{ return a.compare(b) >= 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator==(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) == 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator!=(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) != 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) < 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) > 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<=(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) <= 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>=(const basic_string<Char, Traits, Alloc> &a, const Char *b)
{ return a.compare(b) >= 0; }

// With the C-style string on the left, we have to turn the question around.

template<typename Char, typename Traits, typename Alloc>
bool operator==(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) == 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator!=(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) != 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) > 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) < 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator<=(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) >= 0; }

template<typename Char, typename Traits, typename Alloc>
bool operator>=(const Char *a, const basic_string<Char, Traits, Alloc> &b)
{ return b.compare(a) <= 0; }

// ---- Hashing, so that strings can be keys in an unordered_map ----

template<typename Char, typename Alloc>
struct hash<basic_string<Char, char_traits<Char>, Alloc>> {
    typedef basic_string<Char, char_traits<Char>, Alloc> argument_type;
    typedef size_t result_type;

    size_t operator()(const argument_type &text) const noexcept
    { return hashBytes(text.data(), text.size() * sizeof(Char)); }
};

} // close namespace spectator

#endif
