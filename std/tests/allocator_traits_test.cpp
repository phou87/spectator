// Tests that allocator_traits and pointer_traits use what an allocator or a
// pointer class has, and fill in the rest.

#include <spectator/memory>
#include <spectator/vector>
#include <memory>
#include <type_traits>
#include <vector>
#include "check.h"

struct ManagedClass {
    static int counter;

    ManagedClass() { }
    ManagedClass(const ManagedClass &) { ++counter; }
    explicit ManagedClass(int) { ++counter; }
    ManagedClass(int, int) { ++counter; }
    ManagedClass(int, int, int) { ++counter; }
};

int ManagedClass::counter = 0;

// Class that provides value_type and allocate/deallocate
template<typename T>
struct CustomAllocator1 {
    int counter;
    CustomAllocator1() noexcept : counter(0) { }

    typedef T value_type;

    template<typename U>
    CustomAllocator1(const CustomAllocator1<U> &) noexcept : counter(0) { }

    T *allocate(std::size_t n) { return static_cast<T *>(::operator new(n * sizeof(T))); }
    void deallocate(T *p, std::size_t) { ::operator delete(p); }

    template<typename U>
    void construct(U *p) { ::new (static_cast<void *>(p)) U(); ++counter; }

    // Omit constructor with one integer parameter to test allocator_traits'
    // behavior (should call ::new instead of construct)

    template<typename U>
    void construct(U *p, int, int) { ::new (static_cast<void *>(p)) U(); ++counter; }

    bool operator==(const CustomAllocator1 &) const { return true; }
    bool operator!=(const CustomAllocator1 &) const { return false; }
};

// Class that provides explicit definitions of all traits
template<typename T>
struct CustomAllocator2 {
    typedef T value_type;
    typedef int *pointer;
    typedef const int *const_pointer;
    typedef int *void_pointer;
    typedef int *const_void_pointer;
    typedef char difference_type;
    typedef char size_type;
    typedef std::true_type propagate_on_container_copy_assignment;
    typedef std::true_type propagate_on_container_move_assignment;
    typedef std::true_type propagate_on_container_swap;

    int *allocate(char) { return nullptr; }
    int *allocate(char, int *hint) { return hint; }
    void deallocate(int *, char) { }
    char max_size() const { return 5; }
    CustomAllocator2 select_on_container_copy_construction() const { return CustomAllocator2(3); }

    int number;
    explicit CustomAllocator2(int n = 0) : number(n) { }
};

#define SAME_MEMBER_TYPE(NAME) \
    CHECK(std::is_same<typename Ours::NAME, typename Real::NAME>::value)

// The real allocator_traits should agree with us about all of the types.
template<typename Alloc>
void testMemberTypes()
{
    typedef spectator::allocator_traits<Alloc> Ours;
    typedef std::allocator_traits<Alloc> Real;
    SAME_MEMBER_TYPE(allocator_type); SAME_MEMBER_TYPE(value_type); SAME_MEMBER_TYPE(pointer);
    SAME_MEMBER_TYPE(const_pointer); SAME_MEMBER_TYPE(void_pointer);
    SAME_MEMBER_TYPE(const_void_pointer); SAME_MEMBER_TYPE(difference_type);
    SAME_MEMBER_TYPE(size_type);
    CHECK(Ours::propagate_on_container_copy_assignment::value == Real::propagate_on_container_copy_assignment::value);
    CHECK(Ours::propagate_on_container_move_assignment::value == Real::propagate_on_container_move_assignment::value);
    CHECK(Ours::propagate_on_container_swap::value == Real::propagate_on_container_swap::value);
    CHECK(std::is_same<typename Ours::template rebind_alloc<char>, typename Real::template rebind_alloc<char>>::value);
}

void testDefaults()
{
    typedef CustomAllocator1<ManagedClass> Alloc;
    typedef spectator::allocator_traits<Alloc> Traits;
    Alloc a;

    ManagedClass *ptr = Traits::allocate(a, 1);
    Traits::construct(a, ptr);
    CHECK(a.counter == 1);
    Traits::destroy(a, ptr);

    Traits::construct(a, ptr, 0);
    CHECK(a.counter == 1 && ManagedClass::counter == 1);
    Traits::destroy(a, ptr);

    Traits::construct(a, ptr, 1, 1);
    CHECK(a.counter == 2 && ManagedClass::counter == 1);
    Traits::destroy(a, ptr);

    Traits::construct(a, ptr, 1, 1, 1);
    CHECK(a.counter == 2 && ManagedClass::counter == 2);
    Traits::destroy(a, ptr);
    Traits::deallocate(a, ptr, 1);

    // These did not compile in the first version of this library.
    ptr = Traits::allocate(a, 1, nullptr);
    Traits::deallocate(a, ptr, 1);
    CHECK(Traits::max_size(a) == static_cast<std::size_t>(-1));
    CHECK(Traits::select_on_container_copy_construction(a).counter == a.counter);

    std::vector<int, CustomAllocator1<int>> real = {10, 20, 30};
    spectator::vector<int, CustomAllocator1<int>> ours = {10, 20, 30};
    CHECK(real.size() == 3 && ours.size() == 3 && ours[2] == 30);
}

void testOverrides()
{
    typedef CustomAllocator2<ManagedClass> Alloc;
    typedef spectator::allocator_traits<Alloc> Traits;
    Alloc a;
    int hint;
    CHECK(Traits::max_size(a) == 5 && Traits::allocate(a, 1, &hint) == &hint);
    CHECK(Traits::select_on_container_copy_construction(a).number == 3);
}

template<typename T>
struct BarePointer { };

template<typename T, typename Tag>
struct FullPointer {
    typedef const T element_type;
    typedef short difference_type;
    template<typename U> using rebind = BarePointer<U>;
    static FullPointer pointer_to(const T &) { return FullPointer(); }
};

void testPointerTraits()
{
    typedef spectator::pointer_traits<BarePointer<int>> Bare;
    CHECK(std::is_same<Bare::element_type, int>::value);
    CHECK(std::is_same<Bare::difference_type, std::ptrdiff_t>::value);
    CHECK(std::is_same<Bare::rebind<char>, BarePointer<char>>::value);

    typedef spectator::pointer_traits<FullPointer<int, void>> Full;
    CHECK(std::is_same<Full::element_type, const int>::value);
    CHECK(std::is_same<Full::difference_type, short>::value);
    CHECK(std::is_same<Full::rebind<char>, BarePointer<char>>::value);

    int x = 1;
    CHECK(spectator::pointer_traits<int *>::pointer_to(x) == &x);
    CHECK(std::is_same<spectator::pointer_traits<void *>::rebind<int>, int *>::value);
}

int main()
{
    testMemberTypes<CustomAllocator1<ManagedClass>>();
    testMemberTypes<CustomAllocator2<ManagedClass>>();
    testMemberTypes<std::allocator<int>>();
    testDefaults();
    testOverrides();
    testPointerTraits();
    return finish("allocator_traits and pointer_traits");
}
