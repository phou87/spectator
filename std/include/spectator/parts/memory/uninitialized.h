#ifndef SPECTATOR_UNINITIALIZED
#define SPECTATOR_UNINITIALIZED

#include <new>
#include "../basic_types.h"
#include "../iterator/iterator_traits.h"
#include "../utility/move_forward.h"
#include "addressof.h"

namespace spectator {

// Building objects in memory that does not have any objects in it yet.
//
// With the normal copy(), the destination must already have objects, because it
// assigns to them. You cannot assign to something that was never created.

// Remembers what was built so far. If building one of the objects throws an
// exception, then done() is never reached, and the destructor of this class
// removes the ones that were already there.
template<typename Iterator>
class UninitializedGuard {
public:
    explicit UninitializedGuard(Iterator first) : first_(first), current_(first) { }

    ~UninitializedGuard()
    {
        typedef typename iterator_traits<Iterator>::value_type Value;
        for (; first_ != current_; ++first_)
            spectator::addressof(*first_)->~Value();
    }

    template<typename... Args>
    void build(Args &&... args)
    {
        typedef typename iterator_traits<Iterator>::value_type Value;
        ::new (static_cast<void *>(spectator::addressof(*current_)))
            Value(spectator::forward<Args>(args)...);
        ++current_;
    }

    Iterator current() const { return current_; }

    // All went well, so there is nothing to clean up.
    Iterator done()
    {
        first_ = current_;
        return current_;
    }

private:
    UninitializedGuard(const UninitializedGuard &) = delete;
    UninitializedGuard &operator=(const UninitializedGuard &) = delete;

    Iterator first_;
    Iterator current_;
};

template<typename Iterator, typename OutIterator>
OutIterator uninitialized_copy(Iterator first, Iterator last, OutIterator out)
{
    UninitializedGuard<OutIterator> guard(out);
    for (; first != last; ++first)
        guard.build(*first);
    return guard.done();
}

template<typename Iterator, typename Size, typename OutIterator>
OutIterator uninitialized_copy_n(Iterator first, Size count, OutIterator out)
{
    UninitializedGuard<OutIterator> guard(out);
    for (; count > 0; --count, ++first)
        guard.build(*first);
    return guard.done();
}

template<typename Iterator, typename T>
void uninitialized_fill(Iterator first, Iterator last, const T &value)
{
    UninitializedGuard<Iterator> guard(first);
    while (guard.current() != last)
        guard.build(value);
    guard.done();
}

template<typename Iterator, typename Size, typename T>
Iterator uninitialized_fill_n(Iterator first, Size count, const T &value)
{
    UninitializedGuard<Iterator> guard(first);
    for (; count > 0; --count)
        guard.build(value);
    return guard.done();
}

// Builds a new object each time you write through it. With this, any function
// that writes to an iterator can be used on uninitialized memory.
template<typename OutIterator, typename T>
class raw_storage_iterator : public iterator<output_iterator_tag, void, void, void, void> {
public:
    explicit raw_storage_iterator(OutIterator out) : out_(out) { }

    raw_storage_iterator &operator=(const T &value)
    {
        ::new (static_cast<void *>(spectator::addressof(*out_))) T(value);
        return *this;
    }

    raw_storage_iterator &operator*() { return *this; }
    raw_storage_iterator &operator++() { ++out_; return *this; }
    raw_storage_iterator operator++(int) { raw_storage_iterator old = *this; ++out_; return old; }

private:
    OutIterator out_;
};

// Finds the first place in a block of memory that is lined up well enough. An
// alignment of 8 means that the address must be a multiple of 8. If "size"
// bytes fit there, this updates "pointer" and "space", and returns the pointer.
// If not, it changes nothing and returns null.
inline void *align(size_t alignment, size_t size, void *&pointer, size_t &space)
{
    const size_t misalignment = reinterpret_cast<size_t>(pointer) % alignment;
    const size_t skipped = misalignment == 0 ? 0 : alignment - misalignment;
    if (space < skipped || space - skipped < size) return nullptr;

    space -= skipped;
    pointer = static_cast<char *>(pointer) + skipped;
    return pointer;
}

} // close namespace spectator

#endif
