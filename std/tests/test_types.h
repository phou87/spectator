#ifndef SPECTATOR_TESTS_TEST_TYPES
#define SPECTATOR_TESTS_TEST_TYPES

#include <cstddef>
#include <new>
#include <type_traits>

// An int that keeps an eye on how it is used. It counts how many of them exist,
// so that we can tell if one was forgotten or destroyed twice. It can also
// throw an exception at a chosen moment.
struct Tracked {
    static int alive;
    static int copiesUntilThrow;   // Never throws if this is negative.

    int value;
    Tracked *self;   // Points to itself. If it does not, then something is wrong.

    Tracked(int v = 0) : value(v), self(this) { ++alive; }

    Tracked(const Tracked &other) : value(other.value), self(this)
    {
        maybeThrow();
        ++alive;
    }

    // This is not noexcept, so a vector must not trust it.
    Tracked(Tracked &&other) : value(other.value), self(this)
    {
        maybeThrow();
        other.value = -1;
        ++alive;
    }

    Tracked &operator=(const Tracked &other)
    {
        maybeThrow();
        value = other.value;
        return *this;
    }

    Tracked &operator=(Tracked &&other)
    {
        maybeThrow();
        value = other.value;
        if (this != &other) other.value = -1;
        return *this;
    }

    ~Tracked()
    {
        if (self != this) alive = -1000000;   // This was not a real object!
        self = nullptr;
        --alive;
    }

    static void maybeThrow()
    {
        if (copiesUntilThrow < 0) return;
        if (copiesUntilThrow == 0) {
            copiesUntilThrow = -1;
            throw 42;
        }
        --copiesUntilThrow;
    }

    friend bool operator==(const Tracked &a, const Tracked &b) { return a.value == b.value; }
    friend bool operator<(const Tracked &a, const Tracked &b) { return a.value < b.value; }
};

int Tracked::alive = 0;
int Tracked::copiesUntilThrow = -1;

struct TrackedHash {
    std::size_t operator()(const Tracked &t) const { return t.value % 7; }
};

// Something that can only be moved.
struct MoveOnly {
    int value;

    MoveOnly(int v = 0) : value(v) { }
    MoveOnly(MoveOnly &&other) noexcept : value(other.value) { other.value = -1; }
    MoveOnly &operator=(MoveOnly &&other) noexcept
    {
        value = other.value;
        if (this != &other) other.value = -1;
        return *this;
    }

    friend bool operator<(const MoveOnly &a, const MoveOnly &b) { return a.value < b.value; }
    friend bool operator==(const MoveOnly &a, const MoveOnly &b) { return a.value == b.value; }
};

// An allocator with a number. Memory must go back to one with the same number,
// and it writes that number in front of each block to check it. It only has the
// bare minimum that the standard asks for.
struct AllocatorErrors {
    static long blocks;     // How many blocks were not given back yet.
    static int mistakes;    // How often a block went to the wrong allocator.
};

long AllocatorErrors::blocks = 0;
int AllocatorErrors::mistakes = 0;

template<typename T, bool Propagate>
struct NumberedAllocator {
    typedef T value_type;
    typedef std::integral_constant<bool, Propagate> propagate_on_container_copy_assignment;
    typedef std::integral_constant<bool, Propagate> propagate_on_container_move_assignment;
    typedef std::integral_constant<bool, Propagate> propagate_on_container_swap;

    // It has a second parameter that is not a type, so it needs its own rebind.
    template<typename U>
    struct rebind {
        typedef NumberedAllocator<U, Propagate> other;
    };

    int number;

    explicit NumberedAllocator(int n = 0) : number(n) { }

    template<typename U>
    NumberedAllocator(const NumberedAllocator<U, Propagate> &other) : number(other.number) { }

    struct Label {
        alignas(16) std::size_t count;
        int number;
    };

    T *allocate(std::size_t count)
    {
        Label *label = static_cast<Label *>(::operator new(sizeof(Label) + count * sizeof(T)));
        label->count = count;
        label->number = number;
        ++AllocatorErrors::blocks;
        return reinterpret_cast<T *>(label + 1);
    }

    void deallocate(T *memory, std::size_t count)
    {
        Label *label = reinterpret_cast<Label *>(memory) - 1;
        if (label->count != count || label->number != number) ++AllocatorErrors::mistakes;
        --AllocatorErrors::blocks;
        ::operator delete(label);
    }

    template<typename U>
    bool operator==(const NumberedAllocator<U, Propagate> &other) const
    { return number == other.number; }

    template<typename U>
    bool operator!=(const NumberedAllocator<U, Propagate> &other) const
    { return number != other.number; }
};

#endif
