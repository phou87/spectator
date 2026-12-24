#ifndef SPECTATOR_BASIC_STRING
#define SPECTATOR_BASIC_STRING

#include "../../initializer_list"
#include "../../vector"
#include "../basic_types.h"
#include "../functional/hash.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/reverse_iterator.h"
#include "../memory/allocator.h"
#include "../throw_errors.h"
#include "../type_traits/logic.h"
#include "../utility/move_forward.h"
#include "char_traits.h"

namespace spectator {

// You normally use this under the name "string", which is short for
// basic_string<char>.
//
// The text is in a vector, with an extra 0 at the end that does not count for the
// size. C functions expect that:
//
//     string("cat")   text_:  [ c ][ a ][ t ][ 0 ]
//
// A new string does not have the 0 yet. Then the vector is completely empty.
template<typename Char, typename Traits = char_traits<Char>, typename Alloc = allocator<Char>>
class basic_string {
private:
    typedef vector<Char, Alloc> CharList;

public:
    typedef Traits traits_type;
    typedef Char value_type;
    typedef Alloc allocator_type;
    typedef typename CharList::size_type size_type;
    typedef typename CharList::difference_type difference_type;
    typedef Char &reference;
    typedef const Char &const_reference;
    typedef Char *pointer;
    typedef const Char *const_pointer;
    typedef Char *iterator;
    typedef const Char *const_iterator;
    typedef spectator::reverse_iterator<iterator> reverse_iterator;
    typedef spectator::reverse_iterator<const_iterator> const_reverse_iterator;

    // The largest number. It means "not found" when a function returns it, and "until
    // the end" when you pass it as a count.
    static constexpr size_type npos = static_cast<size_type>(-1);

    // ---- Creating, copying and moving ----
    //
    // The vector does the copying, moving and assigning.

    basic_string() { }
    explicit basic_string(const Alloc &alloc) : text_(alloc) { }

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

    basic_string(const basic_string &other) = default;
    basic_string(basic_string &&other) = default;

    basic_string(const basic_string &other, const Alloc &alloc)
        : text_(other.text_, alloc) { }

    basic_string(basic_string &&other, const Alloc &alloc)
        : text_(spectator::move(other.text_), alloc) { }

    // ---- Assigning ----

    basic_string &operator=(const basic_string &other) = default;
    basic_string &operator=(basic_string &&other) = default;

    basic_string &operator=(const Char *text) { return assign(text); }
    basic_string &operator=(Char c) { return assign(1, c); }
    basic_string &operator=(initializer_list<Char> list) { return assign(list); }

    basic_string &assign(const basic_string &other)
    { return *this = other; }

    basic_string &assign(basic_string &&other)
    { return *this = spectator::move(other); }

    basic_string &assign(const basic_string &other, size_type start, size_type count)
    { return replace(0, size(), other, start, count); }

    basic_string &assign(const Char *text, size_type count)
    { return replace(0, size(), text, count); }

    basic_string &assign(const Char *text)
    { return replace(0, size(), text); }

    basic_string &assign(size_type count, Char c)
    { return replace(0, size(), count, c); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string &assign(InputIterator first, InputIterator last)
    { return replace(begin(), end(), first, last); }

    basic_string &assign(initializer_list<Char> list)
    { return assign(list.begin(), list.size()); }

    allocator_type get_allocator() const noexcept { return text_.get_allocator(); }

    // ---- Iterators ----

    iterator begin() noexcept { return text_.data(); }
    iterator end() noexcept { return begin() + size(); }
    const_iterator begin() const noexcept { return text_.data(); }
    const_iterator end() const noexcept { return begin() + size(); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    const_reverse_iterator crbegin() const noexcept { return rbegin(); }
    const_reverse_iterator crend() const noexcept { return rend(); }

    // ---- Size ----

    size_type size() const noexcept { return text_.empty() ? 0 : text_.size() - 1; }
    size_type length() const noexcept { return size(); }
    size_type capacity() const noexcept { return text_.capacity() == 0 ? 0 : text_.capacity() - 1; }
    size_type max_size() const noexcept { return text_.max_size() - 1; }
    bool empty() const noexcept { return size() == 0; }

    void resize(size_type count, Char c = Char())
    {
        if (count > size()) append(count - size(), c);
        else erase(count);
    }

    // Makes room for this many characters in total.
    void reserve(size_type capacity = 0)
    {
        if (capacity > max_size()) throwLengthError("string: too many characters");
        text_.reserve(capacity + 1);
    }

    void shrink_to_fit() { text_.shrink_to_fit(); }
    void clear() noexcept { text_.clear(); }

    // ---- Looking at characters ----

    // str[str.size()] is allowed, and gives you the 0 at the end.
    const_reference operator[](size_type index) const { return data()[index]; }
    reference operator[](size_type index) { return const_cast<Char &>(data()[index]); }

    reference at(size_type index)
    {
        if (index >= size()) throwOutOfRange("string::at: there is no character with this index");
        return (*this)[index];
    }

    const_reference at(size_type index) const
    {
        if (index >= size()) throwOutOfRange("string::at: there is no character with this index");
        return (*this)[index];
    }

    reference front() { return (*this)[0]; }
    const_reference front() const { return (*this)[0]; }
    reference back() { return (*this)[size() - 1]; }
    const_reference back() const { return (*this)[size() - 1]; }

    // The text as a C-style string, with the 0 at the end.
    const Char *data() const noexcept { return text_.empty() ? &NO_TEXT : text_.data(); }
    const Char *c_str() const noexcept { return data(); }

    basic_string substr(size_type start = 0, size_type count = npos) const
    {
        checkPosition(start);
        return basic_string(data() + start, limitCount(start, count));
    }

    // Copies characters to an array, without a 0 at the end.
    size_type copy(Char *to, size_type count, size_type start = 0) const
    {
        checkPosition(start);
        count = limitCount(start, count);
        Traits::copy(to, data() + start, count);
        return count;
    }

    // ---- Changing ----
    //
    // Everything uses replace(). For example, insert() replaces nothing by some text.

    // Replaces "oldCount" characters, starting at "start", by this text.
    basic_string &replace(size_type start, size_type oldCount,
                          const Char *text, size_type count)
    {
        checkPosition(start);
        oldCount = limitCount(start, oldCount);
        if (count > max_size() - (size() - oldCount))
            throwLengthError("string: too many characters");

        // Copy it first, because it may be a part of this string.
        const CharList added(text, text + count, get_allocator());

        if (text_.empty()) text_.push_back(Char());   // The 0 at the end.
        text_.erase(begin() + start, begin() + start + oldCount);
        text_.insert(begin() + start, added.begin(), added.end());
        return *this;
    }

    basic_string &replace(size_type start, size_type oldCount, size_type count, Char c)
    {
        if (count > max_size() - size()) throwLengthError("string: too many characters");
        const CharList added(count, c, get_allocator());
        return replace(start, oldCount, added.data(), count);
    }

    basic_string &replace(size_type start, size_type oldCount, const Char *text)
    { return replace(start, oldCount, text, Traits::length(text)); }

    basic_string &replace(size_type start, size_type oldCount, const basic_string &other)
    { return replace(start, oldCount, other.data(), other.size()); }

    basic_string &replace(size_type start, size_type oldCount, const basic_string &other,
                          size_type otherStart, size_type count)
    {
        other.checkPosition(otherStart);
        return replace(start, oldCount, other.data() + otherStart,
                       other.limitCount(otherStart, count));
    }

    // The same, with iterators to say what to replace.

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
        const CharList added(newFirst, newLast, get_allocator());
        return replace(first, last, added.data(), added.size());
    }

    // ---- Adding at the end ----

    void push_back(Char c) { append(1, c); }
    void pop_back() { erase(size() - 1); }

    basic_string &append(const Char *text, size_type count)
    { return replace(size(), 0, text, count); }

    basic_string &append(const Char *text)
    { return replace(size(), 0, text); }

    basic_string &append(const basic_string &other)
    { return replace(size(), 0, other); }

    basic_string &append(const basic_string &other, size_type start, size_type count)
    { return replace(size(), 0, other, start, count); }

    basic_string &append(size_type count, Char c)
    { return replace(size(), 0, count, c); }

    template<typename InputIterator,
             typename = typename enable_if<IsIterator<InputIterator>::value>::type>
    basic_string &append(InputIterator first, InputIterator last)
    { return replace(end(), end(), first, last); }

    basic_string &append(initializer_list<Char> list)
    { return append(list.begin(), list.size()); }

    basic_string &operator+=(const basic_string &other) { return append(other); }
    basic_string &operator+=(const Char *text) { return append(text); }
    basic_string &operator+=(initializer_list<Char> list) { return append(list); }
    basic_string &operator+=(Char c) { return append(1, c); }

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
    { return replace(start, count, data(), 0); }

    iterator erase(const_iterator position)
    { return erase(position, position + 1); }

    iterator erase(const_iterator first, const_iterator last)
    {
        const size_type start = first - begin();
        erase(start, last - first);
        return begin() + start;
    }

    void swap(basic_string &other) { text_.swap(other.text_); }

    // ---- Searching ----
    //
    // These return an index, or npos if there is nothing to find.

    // The first place, from "start" onwards, where this text appears.
    size_type find(const Char *text, size_type start, size_type count) const
    {
        for (size_type i = start; i <= size() && count <= size() - i; ++i)
            if (Traits::compare(data() + i, text, count) == 0)
                return i;
        return npos;
    }

    size_type find(const Char *text, size_type start = 0) const
    { return find(text, start, Traits::length(text)); }

    size_type find(const basic_string &text, size_type start = 0) const noexcept
    { return find(text.data(), start, text.size()); }

    size_type find(Char c, size_type start = 0) const noexcept
    { return find(&c, start, 1); }

    // The last place, up to and including "start", where this text appears.
    size_type rfind(const Char *text, size_type start, size_type count) const
    {
        if (count > size()) return npos;
        if (start > size() - count) start = size() - count;

        // An index cannot go below 0, so i is one more than it.
        for (size_type i = start + 1; i > 0; --i)
            if (Traits::compare(data() + i - 1, text, count) == 0)
                return i - 1;
        return npos;
    }

    size_type rfind(const Char *text, size_type start = npos) const
    { return rfind(text, start, Traits::length(text)); }

    size_type rfind(const basic_string &text, size_type start = npos) const noexcept
    { return rfind(text.data(), start, text.size()); }

    size_type rfind(Char c, size_type start = npos) const noexcept
    { return rfind(&c, start, 1); }

    // The first character that is one of these.
    size_type find_first_of(const Char *choices, size_type start, size_type count) const
    { return findForward(choices, start, count, true); }

    size_type find_first_of(const Char *choices, size_type start = 0) const
    { return find_first_of(choices, start, Traits::length(choices)); }

    size_type find_first_of(const basic_string &choices, size_type start = 0) const noexcept
    { return find_first_of(choices.data(), start, choices.size()); }

    size_type find_first_of(Char c, size_type start = 0) const noexcept
    { return find_first_of(&c, start, 1); }

    // The first character that is not one of these.
    size_type find_first_not_of(const Char *choices, size_type start, size_type count) const
    { return findForward(choices, start, count, false); }

    size_type find_first_not_of(const Char *choices, size_type start = 0) const
    { return find_first_not_of(choices, start, Traits::length(choices)); }

    size_type find_first_not_of(const basic_string &choices, size_type start = 0) const noexcept
    { return find_first_not_of(choices.data(), start, choices.size()); }

    size_type find_first_not_of(Char c, size_type start = 0) const noexcept
    { return find_first_not_of(&c, start, 1); }

    // The last character that is one of these.
    size_type find_last_of(const Char *choices, size_type start, size_type count) const
    { return findBackward(choices, start, count, true); }

    size_type find_last_of(const Char *choices, size_type start = npos) const
    { return find_last_of(choices, start, Traits::length(choices)); }

    size_type find_last_of(const basic_string &choices, size_type start = npos) const noexcept
    { return find_last_of(choices.data(), start, choices.size()); }

    size_type find_last_of(Char c, size_type start = npos) const noexcept
    { return find_last_of(&c, start, 1); }

    // The last character that is not one of these.
    size_type find_last_not_of(const Char *choices, size_type start, size_type count) const
    { return findBackward(choices, start, count, false); }

    size_type find_last_not_of(const Char *choices, size_type start = npos) const
    { return find_last_not_of(choices, start, Traits::length(choices)); }

    size_type find_last_not_of(const basic_string &choices, size_type start = npos) const noexcept
    { return find_last_not_of(choices.data(), start, choices.size()); }

    size_type find_last_not_of(Char c, size_type start = npos) const noexcept
    { return find_last_not_of(&c, start, 1); }

    // ---- Comparing ----
    //
    // Returns less than 0 if this string comes first in the dictionary, more than 0 if
    // the other text comes first, and 0 if they are equal.

    int compare(size_type start, size_type count, const Char *text, size_type textCount) const
    {
        checkPosition(start);
        count = limitCount(start, count);

        int result = Traits::compare(data() + start, text, count < textCount ? count : textCount);
        if (result != 0) return result;

        // One is the beginning of the other. The shorter one goes first.
        if (count < textCount) return -1;
        if (count > textCount) return 1;
        return 0;
    }

    int compare(const basic_string &other) const noexcept
    { return compare(0, size(), other.data(), other.size()); }

    int compare(size_type start, size_type count, const basic_string &other) const
    { return compare(start, count, other.data(), other.size()); }

    int compare(size_type start, size_type count, const basic_string &other,
                size_type otherStart, size_type otherCount) const
    {
        other.checkPosition(otherStart);
        return compare(start, count, other.data() + otherStart,
                       other.limitCount(otherStart, otherCount));
    }

    int compare(const Char *text) const
    { return compare(0, size(), text, Traits::length(text)); }

    int compare(size_type start, size_type count, const Char *text) const
    { return compare(start, count, text, Traits::length(text)); }

private:
    static constexpr Char NO_TEXT = Char();   // For a string without the 0.

    void checkPosition(size_type start) const
    { if (start > size()) throwOutOfRange("string: this position is past the end"); }

    // How many characters are there really, if someone asks for "count"?
    size_type limitCount(size_type start, size_type count) const noexcept
    { return count < size() - start ? count : size() - start; }

    // Finds the first character that is one of the choices, or (if "wanted" is false)
    // that is not.
    size_type findForward(const Char *choices, size_type start, size_type count,
                          bool wanted) const
    {
        for (size_type i = start; i < size(); ++i)
            if ((Traits::find(choices, count, data()[i]) != nullptr) == wanted)
                return i;
        return npos;
    }

    size_type findBackward(const Char *choices, size_type start, size_type count,
                           bool wanted) const
    {
        for (size_type i = start < size() ? start + 1 : size(); i > 0; --i)
            if ((Traits::find(choices, count, data()[i - 1]) != nullptr) == wanted)
                return i - 1;
        return npos;
    }

    CharList text_;
};

template<typename Char, typename Traits, typename Alloc>
constexpr typename basic_string<Char, Traits, Alloc>::size_type
basic_string<Char, Traits, Alloc>::npos;

template<typename Char, typename Traits, typename Alloc>
constexpr Char basic_string<Char, Traits, Alloc>::NO_TEXT;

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

// With the C-style string on the left, we turn the question around.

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

#include "../../stdexcept"   // After string, because an exception has one inside.

#endif
