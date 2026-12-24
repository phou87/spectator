#ifndef SPECTATOR_ALLOCATOR
#define SPECTATOR_ALLOCATOR

#include <new>
#include "../../limits"
#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../utility/move_forward.h"
#include "addressof.h"

namespace spectator {

// Where containers get their memory from, unless you tell them otherwise.
//
// "new Thing" finds memory, and builds a Thing in it. Containers need to do those
// separately: the spare room in a vector is memory without objects. So there are
// functions for the memory (allocate and deallocate) and for the objects
// (construct and destroy).
template<typename T>
class allocator {
public:
    typedef T value_type;
    typedef T *pointer;
    typedef const T *const_pointer;
    typedef T &reference;
    typedef const T &const_reference;
    typedef size_t size_type;
    typedef ptrdiff_t difference_type;
    typedef true_type propagate_on_container_move_assignment;

    // How to get an allocator for another type.
    template<typename U>
    struct rebind {
        typedef allocator<U> other;
    };

    allocator() noexcept { }
    allocator(const allocator &) noexcept { }

    template<typename U>
    allocator(const allocator<U> &) noexcept { }

    allocator &operator=(const allocator &) = default;

    pointer address(reference object) const noexcept
    { return spectator::addressof(object); }

    const_pointer address(const_reference object) const noexcept
    { return spectator::addressof(object); }

    // Gets memory, but does not build any objects. (We ignore the hint.)
    pointer allocate(size_type count, const void *hint = nullptr)
    {
        (void)hint;
        if (count > max_size()) throw ::std::bad_alloc();
        return static_cast<pointer>(::operator new(count * sizeof(T)));
    }

    void deallocate(pointer memory, size_type)
    { ::operator delete(memory); }

    size_type max_size() const noexcept
    { return numeric_limits<size_type>::max() / sizeof(T); }

    // This form of "new" builds an object in memory that we already have.
    template<typename U, typename... Args>
    void construct(U *where, Args &&... args)
    { ::new (static_cast<void *>(where)) U(spectator::forward<Args>(args)...); }

    // Calls the destructor, but keeps the memory.
    template<typename U>
    void destroy(U *object)
    { object->~U(); }
};

template<>
class allocator<void> {
public:
    typedef void value_type;
    typedef void *pointer;
    typedef const void *const_pointer;

    template<typename U>
    struct rebind {
        typedef allocator<U> other;
    };
};

// Memory from one allocator can be given back through any other.
template<typename T, typename U>
bool operator==(const allocator<T> &, const allocator<U> &) noexcept
{ return true; }

template<typename T, typename U>
bool operator!=(const allocator<T> &, const allocator<U> &) noexcept
{ return false; }

} // close namespace spectator

#endif
