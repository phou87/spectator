#include <spectator/functional>
#include <spectator/memory>
#include <spectator/string>
#include <spectator/vector>
#include <cstdlib>
#include <type_traits>
#include "check.h"
#include "test_types.h"

using spectator::allocate_shared; using spectator::allocator; using spectator::default_delete;
using spectator::make_shared; using spectator::nullptr_t; using spectator::shared_ptr;
using spectator::unique_ptr; using spectator::weak_ptr;

struct Base { virtual ~Base() { } Tracked tracked; };
struct Derived : public Base { int extra = 5; };

struct CountingDelete {
    static int calls;
    int number = 0;
    template<typename T> void operator()(T *p) { ++calls; delete p; }
    void operator()(nullptr_t) { ++calls; }
};
int CountingDelete::calls = 0;

// A unique_ptr can also own something that is not a real pointer. It only has
// to be able to be null.
struct Handle {
    int number;
    Handle(nullptr_t = nullptr) : number(0) { }
    explicit Handle(int n) : number(n) { }
    friend bool operator==(Handle a, Handle b) { return a.number == b.number; }
    friend bool operator!=(Handle a, Handle b) { return a.number != b.number; }
};

struct HandleCloser {
    typedef Handle pointer;
    static int closed;
    void operator()(Handle handle) { closed = handle.number; }
};
int HandleCloser::closed = 0;

struct AmpersandIsBroken { int x; int operator&() const { return 7; } };

void testUniquePtr()
{
    {
        unique_ptr<Tracked> a(new Tracked(1)), b;
        CHECK(a && !b && a->value == 1 && b == nullptr && a != b);
        b = spectator::move(a);
        CHECK(!a && b->value == 1 && Tracked::alive == 1);
        b.reset(new Tracked(2));
        CHECK(Tracked::alive == 1 && (*b).value == 2);
        swap(a, b);
        Tracked *raw = a.release();
        CHECK(Tracked::alive == 1 && !a);
        delete raw;
        a.reset(new Tracked);
        a = nullptr;
        CHECK(Tracked::alive == 0);
        unique_ptr<Tracked[]> array(new Tracked[3]);
        array[1].value = 5;
        CHECK(array.get()[1].value == 5 && Tracked::alive == 3);
        unique_ptr<Base> base(unique_ptr<Derived>(new Derived));
        base = unique_ptr<Derived>(new Derived);
    }
    CHECK(Tracked::alive == 0);

    CountingDelete deleter;
    {
        unique_ptr<int, CountingDelete &> a(new int(1), deleter);
        a.get_deleter().number = 9;
        unique_ptr<int, CountingDelete> b(new int(2), CountingDelete());
        unique_ptr<void, void (*)(void *)> c(::malloc(1), ::free);
        CHECK(c.get_deleter() == ::free);
    }
    CHECK(CountingDelete::calls == 2 && deleter.number == 9);
    { unique_ptr<Handle, HandleCloser> handle(Handle{42}); CHECK(handle.get().number == 42); }
    CHECK(HandleCloser::closed == 42);

    CHECK(!std::is_copy_constructible<unique_ptr<int>>::value);
    CHECK(!std::is_convertible<unique_ptr<Base>, unique_ptr<Derived>>::value);
    CHECK(!std::is_convertible<int *, unique_ptr<int>>::value);
    CHECK(!std::is_constructible<unique_ptr<Base[]>, unique_ptr<Derived[]>>::value);

    spectator::vector<unique_ptr<int>> v;
    for (int i = 0; i < 20; ++i) v.push_back(unique_ptr<int>(new int(i)));
    v.erase(v.begin() + 3);
    CHECK(*v[3] == 4 && v.size() == 19);
}

struct SelfAware : public spectator::enable_shared_from_this<SelfAware> {
    Tracked tracked;
};

struct ThrowsWhenMade { Tracked tracked; ThrowsWhenMade() { throw 1; } };

// Holds a weak_ptr to itself, which is only cleaned up after the object.
struct Knot { weak_ptr<Knot> self; Tracked tracked; };

void testSharedPtr()
{
    {
        shared_ptr<Base> a(new Derived), b = a, empty;
        CHECK(a.use_count() == 2 && a == b && empty == nullptr && !empty && a.get() == b.get());
        b.reset();
        CHECK(a.unique() && !b);
        shared_ptr<Derived> d = spectator::dynamic_pointer_cast<Derived>(a);
        CHECK(d->extra == 5 && a.use_count() == 2);
        shared_ptr<int> part(d, &d->extra);   // Points to a part, but owns the whole.
        a.reset(); d.reset();
        CHECK(Tracked::alive == 1 && *part == 5);
        part = nullptr;
        CHECK(Tracked::alive == 0);

        shared_ptr<void> anything(new Tracked);   // It still knows how to delete it.
        shared_ptr<const Tracked> constant = make_shared<Tracked>(3);
        CHECK(constant->value == 3 && Tracked::alive == 2);
        shared_ptr<Tracked> changeable = spectator::const_pointer_cast<Tracked>(constant);
        a = shared_ptr<Base>(new Base);
        CHECK(!spectator::dynamic_pointer_cast<Derived>(a));
        const shared_ptr<Base> &same = a;
        a = same;
        CHECK(a.use_count() == 1);
        a = unique_ptr<Derived>(new Derived);
        CHECK(a.use_count() == 1);
        shared_ptr<Base> moved = spectator::move(a);
        CHECK(moved.use_count() == 1 && !a);
    }
    CHECK(Tracked::alive == 0);

    CountingDelete::calls = 0;
    {
        CountingDelete deleter;
        deleter.number = 4;
        shared_ptr<int> a(new int, deleter), b(nullptr, CountingDelete());
        CHECK(spectator::get_deleter<CountingDelete>(a)->number == 4);
        CHECK(spectator::get_deleter<int>(a) == nullptr && b.use_count() == 1);
        unique_ptr<int, CountingDelete &> byReference(new int, deleter);
        shared_ptr<int> c = spectator::move(byReference);
    }
    CHECK(CountingDelete::calls == 3);

    {
        typedef NumberedAllocator<Tracked, false> Alloc;
        shared_ptr<Tracked> a = allocate_shared<Tracked>(Alloc(1), 8);
        CHECK(AllocatorErrors::blocks == 1 && a->value == 8);
        weak_ptr<Tracked> w = a;
        a.reset(new Tracked(9), default_delete<Tracked>(), Alloc(2));
        CHECK(AllocatorErrors::blocks == 2 && w.expired() && Tracked::alive == 1);
    }
    CHECK(AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0 && Tracked::alive == 0);
    CHECK_THROWS(int, make_shared<ThrowsWhenMade>());
    CHECK(Tracked::alive == 0);
}

void testWeakPtr()
{
    weak_ptr<Tracked> w;
    CHECK(w.expired() && !w.lock());
    {
        shared_ptr<Tracked> s = make_shared<Tracked>(1);
        w = s;
        weak_ptr<const Tracked> w2 = w;
        CHECK(w.lock() == s && w2.lock() == s);
        CHECK(s.use_count() == 1 && w.use_count() == 1);
        CHECK(!w.owner_before(s) && !s.owner_before(w));
    }
    CHECK(w.expired() && !w.lock() && Tracked::alive == 0);
    CHECK_THROWS(spectator::bad_weak_ptr, shared_ptr<Tracked> failed(w));

    {
        shared_ptr<SelfAware> a = make_shared<SelfAware>(), b = a->shared_from_this();
        shared_ptr<SelfAware> c(new SelfAware), d = c->shared_from_this();
        const SelfAware &constant = *a;
        CHECK(a == b && a.use_count() == 2 && d == c && constant.shared_from_this() == a);
        SelfAware copy = *a;
        CHECK_THROWS(spectator::bad_weak_ptr, copy.shared_from_this());
        shared_ptr<SelfAware> e(unique_ptr<SelfAware>(new SelfAware));
        CHECK(e->shared_from_this() == e);
    }
    { shared_ptr<Knot> knot = make_shared<Knot>(); knot->self = knot; }
    { shared_ptr<Knot> knot(new Knot); knot->self = knot; }
    CHECK(Tracked::alive == 0);
}

void testUninitialized()
{
    AmpersandIsBroken broken;
    CHECK(static_cast<void *>(spectator::addressof(broken)) == static_cast<void *>(&broken.x));

    alignas(Tracked) char memory[10 * sizeof(Tracked)];
    Tracked *start = reinterpret_cast<Tracked *>(memory);
    {
        Tracked values[5] = {1, 2, 3, 4, 5};
        CHECK(spectator::uninitialized_copy(values, values + 5, start) == start + 5);
        CHECK(start[4].value == 5 && spectator::uninitialized_fill_n(start + 5, 2, Tracked(8)) == start + 7);
        CHECK(spectator::uninitialized_copy_n(values, 2, start + 7) == start + 9 && start[8].value == 2);
        spectator::uninitialized_fill(start + 9, start + 10, Tracked(9));
        CHECK(Tracked::alive == 15);
        for (int i = 0; i < 10; ++i) start[i].~Tracked();
        for (int moment = 0; moment < 5; ++moment) {
            Tracked::copiesUntilThrow = moment;
            CHECK_THROWS(int, spectator::uninitialized_copy(values, values + 5, start));
            CHECK(Tracked::alive == 5);
        }
        spectator::raw_storage_iterator<Tracked *, Tracked> raw(start);
        *raw++ = values[2];
        CHECK(start[0].value == 3);
        start[0].~Tracked();
    }
    CHECK(Tracked::alive == 0);

    alignas(16) char bytes[64];
    void *p = bytes + 1;
    std::size_t space = 63;
    CHECK(spectator::align(16, 8, p, space) == bytes + 16 && p == bytes + 16 && space == 48);
    CHECK(spectator::align(16, 49, p, space) == nullptr && space == 48);
    CHECK(spectator::align(16, 48, p, space) == bytes + 16);
}

int main()
{
    testUniquePtr();
    testSharedPtr();
    testWeakPtr();
    testUninitialized();
    {
        unique_ptr<Tracked[]> array(new Tracked[3]);
        array.reset(new Tracked[2]);
        CHECK(Tracked::alive == 2);
        array.reset();
        CHECK(Tracked::alive == 0 && array == nullptr);
    }
    return finish("memory");
}
