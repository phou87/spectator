// Tests for vector, deque, list and forward_list.
//
// Most of this does the same random things to one of our containers and to a
// real std::vector, and checks each time that they have the same elements.

#include <spectator/algorithm>
#include <spectator/deque>
#include <spectator/forward_list>
#include <spectator/list>
#include <spectator/string>
#include <spectator/vector>
#include <algorithm>
#include <list>
#include <random>
#include <stdexcept>
#include <vector>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

std::mt19937 generator(2024);
int randomInt(int limit) { return generator() % limit; }

template<typename Container, typename Real>
bool sameElements(const Container &a, const Real &b)
{
    typename Container::const_iterator it = a.begin();
    for (const Tracked &element : b) {
        if (it == a.end() || !(*it == element)) return false;
        ++it;
    }
    return it == a.end();
}

// Also goes through it backwards.
template<typename Container, typename Real>
bool sameBothWays(const Container &a, const Real &b)
{
    if (a.size() != b.size() || a.empty() != b.empty() || !sameElements(a, b)) return false;
    typename Container::const_reverse_iterator it = a.rbegin();
    for (int i = b.size() - 1; i >= 0; --i, ++it)
        if (it == a.rend() || !(*it == b[i])) return false;
    return it == a.rend();
}

template<typename Container>
typename Container::iterator at(Container &c, int index)
{ return ours::next(c.begin(), index); }

// Only for vector and deque.
template<typename Container>
void checkIndexing(const Container &a, const std::vector<Tracked> &b, ours::random_access_iterator_tag)
{
    for (std::size_t i = 0; i < b.size(); ++i)
        CHECK(a[i] == b[i] && a.at(i) == b[i] && a.begin()[i] == b[i]);
    CHECK_THROWS(ours::out_of_range, a.at(b.size()));
    CHECK(a.end() - a.begin() == long(b.size()) && a.begin() <= a.end());
}

template<typename Container>
void checkIndexing(const Container &, const std::vector<Tracked> &, ours::bidirectional_iterator_tag) { }

template<typename Container, typename Real>
void addAtFront(Container &a, Real &b, int x, std::true_type)
{
    a.push_front(x);
    b.insert(b.begin(), x);
}

template<typename Container, typename Real>
void addAtFront(Container &, Real &, int, std::false_type) { }

template<typename Container, bool HasPushFront>
void testRandomly()
{
    typedef typename Container::allocator_type Alloc;
    typedef std::integral_constant<bool, HasPushFront> CanPushFront;
    {
        Container a((Alloc(1))), other((Alloc(2)));
        std::vector<Tracked> b, realOther;

        for (int step = 0; step < 6000; ++step) {
            int size = b.size();
            int i = randomInt(size + 1), j = i + randomInt(size - i + 1), x = randomInt(100);
            typename Container::iterator result;

            switch (randomInt(21)) {
            case 0: case 1: case 2: a.push_back(x); b.push_back(x); break;
            case 3: case 4: addAtFront(a, b, x, CanPushFront()); break;
            case 5:
                result = a.insert(at(a, i), Tracked(x)); b.insert(b.begin() + i, x);
                CHECK(result == at(a, i));
                break;
            case 6:
                result = a.insert(at(a, i), j - i, x); b.insert(b.begin() + i, j - i, x);
                CHECK(result == at(a, i));
                break;
            case 7: {
                int values[] = {x, x + 1, x + 2, x + 3};
                result = a.insert(at(a, i), values, values + 4); b.insert(b.begin() + i, values, values + 4);
                CHECK(result == at(a, i));
                break;
            }
            case 8:
                if (size > 0) {   // Inserting one of its own elements.
                    int k = randomInt(size);
                    Tracked copy = b[k];
                    a.insert(at(a, i), *at(a, k)); b.insert(b.begin() + i, copy);
                    copy = b[k];
                    a.push_back(*at(a, k)); b.push_back(copy);
                    copy = b[k];
                    a.insert(at(a, i), 3, *at(a, k)); b.insert(b.begin() + i, 3, copy);
                }
                break;
            case 9: case 10:
                if (i < size) {
                    result = a.erase(at(a, i)); b.erase(b.begin() + i);
                    CHECK(result == at(a, i));
                }
                break;
            case 11: case 12:
                result = a.erase(at(a, i), at(a, j)); b.erase(b.begin() + i, b.begin() + j);
                CHECK(result == at(a, i));
                break;
            case 13: if (size > 0) { a.pop_back(); b.pop_back(); } break;
            case 14: a.resize(j); b.resize(j); break;
            case 15: a.resize(size + 5, x); b.resize(size + 5, x); break;
            case 16:
                if (HasPushFront || size % 2 == 0) {
                    Container copy(a);
                    CHECK(copy == a);
                    a = copy;
                    Container moved(spectator::move(copy));
                    CHECK(sameBothWays(moved, b) && copy.empty());
                    a = spectator::move(moved);
                }
                break;
            case 17:
                if (Container::allocator_type::propagate_on_container_swap::value) {
                    a.swap(other); b.swap(realOther);
                } else {
                    Container temporary(spectator::move(a));
                    a = spectator::move(other); other = spectator::move(temporary);
                    b.swap(realOther);
                }
                break;
            case 18: other = a; realOther = b; break;
            case 19: {
                Container third(a, Alloc(3)), fourth(spectator::move(third), Alloc(4));
                CHECK(fourth == a && third.empty());
                other = spectator::move(fourth); realOther = b;
                CHECK(fourth.empty());
                break;
            }
            case 20: a.assign(7, x); b.assign(7, x); break;
            }
            CHECK(sameBothWays(a, b));
            CHECK(sameBothWays(other, realOther));
            if (step % 50 == 0)
                checkIndexing(a, b, typename ours::iterator_traits<typename Container::iterator>::iterator_category());
            CHECK((a < other) == (b < realOther) && (a == other) == (b == realOther));
            if (b.size() > 300) { a.clear(); b.clear(); }
        }
    }
    CHECK(Tracked::alive == 0 && AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0);
}

// Throws an exception at every possible moment, and checks that nothing leaks
// and that the container still makes sense.
template<typename Container>
void testExceptions()
{
    for (int operation = 0; operation < 9; ++operation) {
        for (int moment = 0; moment < 200; ++moment) {
            bool hasThrown = false;
            {
                Container a;
                for (int i = 0; i < 20; ++i) a.push_back(i);
                const Container original(a);
                int before = Tracked::alive;
                Tracked::copiesUntilThrow = moment;
                try {
                    if (operation == 0) for (int i = 0; i < 30; ++i) a.push_back(i);
                    if (operation == 1) a.insert(at(a, 5), 10, 7);
                    if (operation == 2) a.erase(at(a, 3), at(a, 6));
                    if (operation == 3) Container copy(a);
                    if (operation == 4) { Container copy; copy = a; }
                    if (operation == 5) a.insert(at(a, 5), original.begin(), original.end());
                    if (operation == 6) a.resize(60, 3);
                    if (operation == 7) a.assign(50, 3);
                    if (operation == 8) Container(30, 5).swap(a);
                } catch (int) { hasThrown = true; }
                Tracked::copiesUntilThrow = -1;
                CHECK(Tracked::alive - before == long(a.size()) - 20);
                for (const Tracked &t : a) CHECK(t.self == &t);
                if (operation == 3) CHECK(a == original);
            }
            CHECK(Tracked::alive == 0);
            if (!hasThrown) break;
        }
    }
}

void testVector()
{
    ours::vector<int> v(3, 1), w = {1, 2, 3};
    CHECK(v.size() == 3 && v[2] == 1 && w.back() == 3 && w.front() == 1);
    CHECK(v < w && v != w && ours::vector<int>(4) == ours::vector<int>({0, 0, 0, 0}));
    v.reserve(100);
    CHECK(v.capacity() == 100);
    int *data = v.data();
    for (int i = 0; i < 97; ++i) v.push_back(i);
    CHECK(v.data() == data);
    v.resize(5);
    v.shrink_to_fit();
    CHECK(v.capacity() == 5);
    CHECK_THROWS(ours::length_error, v.reserve(v.max_size() + 1));
    CHECK_THROWS(ours::length_error, v.insert(v.begin(), v.max_size(), 1));
    CHECK(v.size() == 5);
    data = v.data();
    ours::vector<int> moved = ours::move(v);
    CHECK(moved.data() == data && v.empty() && v.capacity() == 0);
    ours::vector<int> &same = moved;
    moved = same;
    CHECK(moved.size() == 5);
    v = {4, 5};
    v.insert(v.end(), {6, 7});
    v.emplace(v.begin(), 3);
    CHECK(v == ours::vector<int>({3, 4, 5, 6, 7}));

    ours::vector<MoveOnly> m;
    for (int i = 0; i < 10; ++i) m.push_back(MoveOnly(i));
    m.insert(m.begin() + 5, MoveOnly(50));
    m.erase(m.begin());
    CHECK(m[4].value == 50 && m[9].value == 9);

    // If growing fails, then push_back must not have changed anything.
    ours::vector<Tracked> t;
    for (int i = 0; i < 8; ++i) t.push_back(i);
    const ours::vector<Tracked> old = t;
    CHECK(t.capacity() == 8);
    Tracked::copiesUntilThrow = 5;
    CHECK_THROWS(int, t.push_back(Tracked(1)));
    CHECK(t == old);
}

void testVectorBool()
{
    ours::vector<bool> a;
    std::vector<bool> b;
    for (int step = 0; step < 6000; ++step) {
        int i = randomInt(b.size() + 1), j = i + randomInt(b.size() - i + 1);
        bool x = randomInt(2);
        switch (randomInt(9)) {
        case 0: case 1: a.push_back(x); b.push_back(x); break;
        case 2: a.insert(a.begin() + i, x); b.insert(b.begin() + i, x); break;
        case 3: a.insert(a.begin() + i, j - i, x); b.insert(b.begin() + i, j - i, x); break;
        case 4: a.erase(a.begin() + i, a.begin() + j); b.erase(b.begin() + i, b.begin() + j); break;
        case 5: a.flip(); b.flip(); break;
        case 6: if (!b.empty()) { a.pop_back(); b.pop_back(); } break;
        case 7: a.resize(j + 70, x); b.resize(j + 70, x); break;
        case 8: if (i < int(b.size())) { a[i] = x; b[i] = x; a[i].flip(); b[i].flip(); swap(a[0], a[i]); b.swap(b[0], b[i]); } break;
        }
        bool isSame = a.size() == b.size();
        for (std::size_t k = 0; isSame && k < b.size(); ++k) isSame = a[k] == b[k];
        CHECK(isSame);
        if (b.size() > 400) { a.clear(); b.clear(); }
    }
    ours::vector<bool> c = {true, false, true}, d(c), e(ours::move(d));
    CHECK(c == e && d.empty() && c.front() && c.at(2) && !c.at(1) && ~c[1]);
    CHECK_THROWS(ours::out_of_range, c.at(3));
    ours::sort(c.begin(), c.end());
    CHECK(c == ours::vector<bool>({false, true, true}) && e != c && c < e);
    d.swap(c);
    CHECK(c.empty() && d.size() == 3);
}

void testDeque()
{
    // Used as a queue, it should keep using the same few blocks.
    typedef NumberedAllocator<int, false> Alloc;
    {
        ours::deque<int, Alloc> q;
        long most = 0;
        for (int i = 0; i < 200000; ++i) {
            q.push_back(i);
            if (i >= 100) { CHECK(q.front() == i - 100); q.pop_front(); }
            most = std::max(most, AllocatorErrors::blocks);
        }
        CHECK(most < 12);
        for (int i = 0; i < 200000; ++i) { q.push_front(i); q.pop_back(); }
        CHECK(q.size() == 100 && q.front() == 199999 && AllocatorErrors::blocks < 12);
    }
    CHECK(AllocatorErrors::blocks == 0);

    // Adding at the ends must not move the elements that are already there.
    ours::deque<int> d(1, 42);
    int *element = &d[0];
    for (int i = 0; i < 5000; ++i) { d.push_back(i); d.push_front(i); }
    CHECK(&d[5000] == element && *element == 42);
    for (int i = 0; i < 4900; ++i) { d.pop_back(); d.pop_front(); }
    d.shrink_to_fit();
    CHECK(&d[100] == element && d.size() == 201);
    d.clear();
    d.shrink_to_fit();
    d.push_front(1);
    CHECK(d.size() == 1 && d.front() == 1 && d.back() == 1);
}

template<typename T>
std::vector<int> valuesOf(const T &list)
{
    std::vector<int> result;
    for (const Tracked &t : list) result.push_back(t.value);
    return result;
}

typedef std::vector<int> Values;

void testLists()
{
    for (int round = 0; round < 500; ++round) {
        ours::list<Tracked> a, b;
        ours::forward_list<Tracked> fa, fb;
        std::list<Tracked> ra, rb;
        for (int i = randomInt(30); i > 0; --i) { int x = randomInt(10); a.push_front(x); fa.push_front(x); ra.push_front(x); }
        for (int i = randomInt(30); i > 0; --i) { int x = randomInt(10); b.push_front(x); fb.push_front(x); rb.push_front(x); }
        #define SAME_LISTS() CHECK(valuesOf(a) == valuesOf(ra) && valuesOf(fa) == valuesOf(ra) && \
            a.size() == ra.size() && valuesOf(b) == valuesOf(rb) && valuesOf(fb) == valuesOf(rb) && b.size() == rb.size())
        a.reverse(); fa.reverse(); ra.reverse(); SAME_LISTS();
        a.unique(); fa.unique(); ra.unique(); SAME_LISTS();
        a.sort(); fa.sort(); ra.sort(); b.sort(); fb.sort(); rb.sort(); SAME_LISTS();
        a.merge(b); fa.merge(fb); ra.merge(rb); SAME_LISTS();
        a.remove(3); fa.remove(3); ra.remove(3); SAME_LISTS();
        a.swap(b); fa.swap(fb); ra.swap(rb); SAME_LISTS();
        auto isOdd = [](const Tracked &t) { return t.value % 2 != 0; };
        b.remove_if(isOdd); fb.remove_if(isOdd); rb.remove_if(isOdd); SAME_LISTS();
        a.swap(a); b.swap(a); ra.swap(rb); fa.swap(fb); SAME_LISTS();
        CHECK(sameBothWays(a, std::vector<Tracked>(ra.begin(), ra.end())));
    }
    CHECK(Tracked::alive == 0);

    ours::list<Tracked> a = {1, 2, 3, 4, 5}, b = {10, 20};
    ours::list<Tracked>::iterator three = ours::next(a.begin(), 2);
    b.splice(ours::next(b.begin()), a, three);
    CHECK(valuesOf(b) == Values({10, 3, 20}) && valuesOf(a) == Values({1, 2, 4, 5}) && three->value == 3);
    a.splice(a.begin(), a, ours::next(a.begin(), 2), a.end());
    CHECK(valuesOf(a) == Values({4, 5, 1, 2}) && a.size() == 4);
    a.splice(a.end(), b, b.begin(), ours::next(b.begin(), 2));
    CHECK(valuesOf(a) == Values({4, 5, 1, 2, 10, 3}) && a.size() == 6 && b.size() == 1);
    a.splice(a.begin(), a, a.begin());
    a.splice(ours::next(a.begin()), a, a.begin());
    CHECK(valuesOf(a) == Values({4, 5, 1, 2, 10, 3}));
    a.remove(a.front());   // The value is inside the element that is removed.
    CHECK(valuesOf(a) == Values({5, 1, 2, 10, 3}));

    // An exception while sorting must not lose any elements.
    int calls = 0;
    CHECK_THROWS(int, a.sort([&](const Tracked &x, const Tracked &y) { if (++calls == 4) throw 1; return x < y; }));
    CHECK(a.size() == 5 && valuesOf(a).size() == 5);
    calls = 0;
    ours::forward_list<Tracked> f = {5, 1, 2, 10, 3};
    CHECK_THROWS(int, f.sort([&](const Tracked &x, const Tracked &y) { if (++calls == 4) throw 1; return x < y; }));
    CHECK(valuesOf(f).size() == 5);

    f = {1, 2, 3};
    f.insert_after(f.begin(), {7, 8});
    CHECK(valuesOf(f) == Values({1, 7, 8, 2, 3}));
    CHECK(f.erase_after(f.begin())->value == 8);
    f.erase_after(f.begin(), f.end());
    CHECK(valuesOf(f) == Values({1}));
    f.resize(3, 9);
    f.resize(4);
    CHECK(valuesOf(f) == Values({1, 9, 9, 0}));
    f.resize(2);
    ours::forward_list<Tracked> g = {5, 6, 7};
    f.splice_after(f.begin(), g, g.begin());
    CHECK(valuesOf(f) == Values({1, 6, 9}) && valuesOf(g) == Values({5, 7}));
    f.splice_after(f.before_begin(), g);
    CHECK(valuesOf(f) == Values({5, 7, 1, 6, 9}) && g.empty());
    CHECK(f > g && f != g && ours::forward_list<Tracked>(f) == f);
    f.assign(2, 4);
    CHECK(valuesOf(f) == Values({4, 4}));

    typedef ours::forward_list<Tracked, NumberedAllocator<Tracked, false>> Numbered;
    typedef NumberedAllocator<Tracked, false> Alloc;
    {
        Numbered x({1, 2}, Alloc(1)), y({3}, Alloc(2));
        x = ours::move(y);
        CHECK(valuesOf(x) == Values({3}) && y.empty() && x.get_allocator().number == 1);
        Numbered z(ours::move(x), Alloc(3));
        CHECK(valuesOf(z) == Values({3}));
        y = z;
        CHECK(y == z && y.get_allocator().number == 2);
    }
    CHECK(AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0);
}

int main()
{
    testRandomly<ours::vector<Tracked, NumberedAllocator<Tracked, false>>, false>();
    testRandomly<ours::vector<Tracked, NumberedAllocator<Tracked, true>>, false>();
    testRandomly<ours::deque<Tracked, NumberedAllocator<Tracked, false>>, true>();
    testRandomly<ours::deque<Tracked, NumberedAllocator<Tracked, true>>, true>();
    testRandomly<ours::list<Tracked, NumberedAllocator<Tracked, false>>, true>();
    testRandomly<ours::list<Tracked, NumberedAllocator<Tracked, true>>, true>();
    testExceptions<ours::vector<Tracked>>();
    testExceptions<ours::deque<Tracked>>();
    testExceptions<ours::list<Tracked>>();
    testVector();
    testVectorBool();
    testDeque();
    testLists();
    const ours::deque<int> numbers = {1, 2, 3};
    CHECK(numbers.front() == 1 && numbers.back() == 3);
    CHECK(Tracked::alive == 0);
    return finish("vector, deque, list and forward_list");
}
