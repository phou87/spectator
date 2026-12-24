// Runs our algorithms and the real ones on the same random numbers, and checks
// that the results are the same.

#include <spectator/algorithm>
#include <spectator/forward_list>
#include <spectator/functional>
#include <spectator/iterator>
#include <spectator/list>
#include <spectator/numeric>
#include <spectator/string>
#include <spectator/vector>
#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <random>
#include <vector>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

typedef std::vector<int> Real;
typedef const int *It;

std::mt19937 generator(12345);

int randomInt(int limit) { return generator() % limit; }

Real randomNumbers(int size, int limit)
{
    Real result(size);
    for (int &x : result) x = randomInt(limit);
    return result;
}

bool isEven(int x) { return x % 2 == 0; }
bool isGreater(int a, int b) { return a > b; }
bool isSameHalf(int a, int b) { return a / 2 == b / 2; }

// Runs both on their own copy, and compares what they did and what they return.
template<typename OurFunction, typename RealFunction>
bool sameEffect(const Real &input, OurFunction ourFunction, RealFunction realFunction)
{
    Real a = input, b = input;
    long resultA = ourFunction(a.data(), a.data() + a.size()) - a.data();
    long resultB = realFunction(b.data(), b.data() + b.size()) - b.data();
    return a == b && resultA == resultB;
}

// For algorithms that write to another place.
template<typename OurFunction, typename RealFunction>
bool sameOutput(OurFunction ourFunction, RealFunction realFunction)
{
    int a[512], b[512];
    long sizeA = ourFunction(a) - a;
    long sizeB = realFunction(b) - b;
    return sizeA == sizeB && std::equal(a, a + sizeA, b);
}

#define SAME_RESULT(...) CHECK(ours::__VA_ARGS__ == std::__VA_ARGS__)
#define SAME_EFFECT(INPUT, ...) CHECK(sameEffect(INPUT, \
    [&](int *f, int *l) { (void)f; (void)l; return ours::__VA_ARGS__; }, \
    [&](int *f, int *l) { (void)f; (void)l; return std::__VA_ARGS__; }))
#define SAME_EFFECT_NO_RESULT(INPUT, ...) CHECK(sameEffect(INPUT, \
    [&](int *f, int *l) { ours::__VA_ARGS__; return l; }, \
    [&](int *f, int *l) { std::__VA_ARGS__; return l; }))
#define SAME_OUTPUT(...) CHECK(sameOutput( \
    [&](int *out) { return ours::__VA_ARGS__; }, [&](int *out) { return std::__VA_ARGS__; }))

void testReading(const Real &v, const Real &w)
{
    It f = v.data(), l = f + v.size(), wf = w.data(), wl = wf + w.size();
    int x = randomInt(10);

    SAME_RESULT(all_of(f, l, isEven)); SAME_RESULT(any_of(f, l, isEven));
    SAME_RESULT(none_of(f, l, isEven));
    SAME_RESULT(count(f, l, x)); SAME_RESULT(count_if(f, l, isEven));
    SAME_RESULT(find(f, l, x)); SAME_RESULT(find_if(f, l, isEven));
    SAME_RESULT(find_if_not(f, l, isEven));
    SAME_RESULT(find_first_of(f, l, wf, wl)); SAME_RESULT(find_first_of(f, l, wf, wl, isSameHalf));
    SAME_RESULT(adjacent_find(f, l)); SAME_RESULT(adjacent_find(f, l, isGreater));
    SAME_RESULT(min_element(f, l)); SAME_RESULT(max_element(f, l));
    SAME_RESULT(min_element(f, l, isGreater)); SAME_RESULT(max_element(f, l, isGreater));
    CHECK(ours::minmax_element(f, l).first == std::minmax_element(f, l).first);
    CHECK(ours::minmax_element(f, l).second == std::minmax_element(f, l).second);
    SAME_RESULT(lexicographical_compare(f, l, wf, wl));
    SAME_RESULT(lexicographical_compare(f, l, wf, wl, isGreater));
    SAME_RESULT(is_sorted(f, l)); SAME_RESULT(is_sorted_until(f, l));
    SAME_RESULT(is_heap(f, l)); SAME_RESULT(is_heap_until(f, l));
    SAME_RESULT(is_partitioned(f, l, isEven));

    // Look for a small piece of itself, and for something random.
    if (!v.empty()) {
        It start = f + randomInt(v.size());
        It stop = start + randomInt(std::min<int>(4, l - start) + 1);
        SAME_RESULT(search(f, l, start, stop)); SAME_RESULT(find_end(f, l, start, stop));
    }
    It shortEnd = wf + std::min<int>(2, w.size());
    SAME_RESULT(search(f, l, wf, shortEnd)); SAME_RESULT(search(f, l, wf, shortEnd, isSameHalf));
    SAME_RESULT(find_end(f, l, wf, shortEnd, isSameHalf));
    for (int count = 0; count < 4; ++count) {
        SAME_RESULT(search_n(f, l, count, x)); SAME_RESULT(search_n(f, l, count, x, isSameHalf));
    }

    if (v.size() <= w.size()) {
        SAME_RESULT(equal(f, l, wf)); SAME_RESULT(equal(f, l, wf, isSameHalf));
        CHECK(ours::mismatch(f, l, wf).first == std::mismatch(f, l, wf).first);
        SAME_RESULT(is_permutation(f, l, wf));
        SAME_RESULT(inner_product(f, l, wf, 3));
        SAME_RESULT(inner_product(f, l, wf, 3, std::plus<int>(), std::minus<int>()));
    }
    Real shuffled = v;
    std::shuffle(shuffled.begin(), shuffled.end(), generator);
    CHECK(ours::is_permutation(f, l, shuffled.data()));
    CHECK(ours::equal(f, l, v.data()));
    SAME_RESULT(accumulate(f, l, 5)); SAME_RESULT(accumulate(f, l, 1, std::minus<int>()));
}

void testChanging(const Real &v, const Real &w)
{
    It vf = v.data(), vl = vf + v.size();
    int x = randomInt(10), size = v.size();
    int middle = randomInt(size + 1);

    SAME_EFFECT(v, remove(f, l, x)); SAME_EFFECT(v, remove_if(f, l, isEven));
    SAME_EFFECT(v, unique(f, l)); SAME_EFFECT(v, unique(f, l, isSameHalf));
    SAME_EFFECT(v, rotate(f, f + middle, l)); SAME_EFFECT(v, stable_partition(f, l, isEven));
    SAME_EFFECT_NO_RESULT(v, replace(f, l, x, 99)); SAME_EFFECT_NO_RESULT(v, replace_if(f, l, isEven, 7));
    SAME_EFFECT_NO_RESULT(v, fill(f, l, 3)); SAME_EFFECT_NO_RESULT(v, reverse(f, l));
    SAME_EFFECT_NO_RESULT(v, iota(f, l, 3));
    SAME_EFFECT(v, copy(f + middle, l, f)); SAME_EFFECT(v, copy_backward(f, f + middle, l));
    SAME_EFFECT(v, move(f + middle, l, f)); SAME_EFFECT(v, move_backward(f, f + middle, l));
    SAME_EFFECT(v, swap_ranges(f, f + size / 2, l - size / 2)); SAME_EFFECT(v, fill_n(f, middle, 4));
    SAME_EFFECT_NO_RESULT(v, sort(f, l)); SAME_EFFECT_NO_RESULT(v, sort(f, l, isGreater));
    SAME_EFFECT_NO_RESULT(v, stable_sort(f, l)); SAME_EFFECT_NO_RESULT(v, next_permutation(f, l));
    SAME_EFFECT_NO_RESULT(v, prev_permutation(f, l));

    SAME_OUTPUT(copy(vf, vl, out)); SAME_OUTPUT(copy_n(vf, middle, out));
    SAME_OUTPUT(copy_if(vf, vl, out, isEven)); SAME_OUTPUT(remove_copy(vf, vl, out, x));
    SAME_OUTPUT(remove_copy_if(vf, vl, out, isEven)); SAME_OUTPUT(replace_copy(vf, vl, out, x, 99));
    SAME_OUTPUT(replace_copy_if(vf, vl, out, isEven, 99)); SAME_OUTPUT(unique_copy(vf, vl, out));
    SAME_OUTPUT(reverse_copy(vf, vl, out)); SAME_OUTPUT(rotate_copy(vf, vf + middle, vl, out));
    SAME_OUTPUT(transform(vf, vl, out, [](int a) { return a * 3; }));
    SAME_OUTPUT(partial_sum(vf, vl, out)); SAME_OUTPUT(adjacent_difference(vf, vl, out));
    SAME_OUTPUT(partial_sum(vf, vl, out, std::minus<int>()));
    if (v.size() <= w.size()) {
        SAME_OUTPUT(transform(vf, vl, w.data(), out, std::plus<int>()));
    }

    Real a = v;
    int *split = ours::partition(a.data(), a.data() + size, isEven);
    CHECK(std::all_of(a.data(), split, isEven) && std::none_of(split, a.data() + size, isEven));
    CHECK(std::is_permutation(a.begin(), a.end(), v.begin()));
    CHECK(ours::partition_point(a.data(), a.data() + size, isEven) == split);

    int evens[512], odds[512];
    ours::pair<int *, int *> ends = ours::partition_copy(vf, vl, evens, odds, isEven);
    CHECK(ends.first - evens == std::count_if(vf, vl, isEven) && ends.second - odds + (ends.first - evens) == size);

    a = v;
    ours::shuffle(a.data(), a.data() + size, generator);
    CHECK(std::is_permutation(a.begin(), a.end(), v.begin()));
    a = v;
    ours::random_shuffle(a.data(), a.data() + size);
    CHECK(std::is_permutation(a.begin(), a.end(), v.begin()));
}

void testSorting(const Real &v)
{
    int size = v.size();
    Real sorted = v;
    std::sort(sorted.begin(), sorted.end());
    int middle = randomInt(size + 1);

    Real a = v;
    int *f = a.data(), *l = f + size;
    ours::partial_sort(f, f + middle, l);
    CHECK(std::equal(f, f + middle, sorted.begin()) && std::is_permutation(f, l, v.begin()));
    a = v;
    ours::nth_element(f, f + middle, l);
    CHECK(std::is_permutation(f, l, v.begin()));
    if (middle < size) {
        CHECK(f[middle] == sorted[middle]);
        for (int i = 0; i < size; ++i) CHECK(i < middle ? f[i] <= f[middle] : f[i] >= f[middle]);
    }
    Real part(middle);
    It v0 = v.data();
    int *end = ours::partial_sort_copy(v0, v0 + size, part.data(), part.data() + middle);
    CHECK(end == part.data() + middle && std::equal(part.begin(), part.end(), sorted.begin()));

    a = v;
    ours::make_heap(f, l);
    CHECK(std::is_heap(f, l));
    if (size > 0) {
        ours::pop_heap(f, l);
        CHECK(std::is_heap(f, l - 1) && f[size - 1] == sorted[size - 1]);
        f[size - 1] = 5;
        ours::push_heap(f, l);
        CHECK(std::is_heap(f, l));
    }
    ours::sort_heap(f, l);
    CHECK(std::is_sorted(f, l));

    // Is stable_sort stable? Sort on the tens, and see if the units stay in order.
    a.assign(size, 0);
    for (int i = 0; i < size; ++i) a[i] = v[i] * 1000 + i;
    ours::stable_sort(a.data(), a.data() + size, [](int x, int y) { return x / 1000 < y / 1000; });
    CHECK(std::is_sorted(a.begin(), a.end()));
}

void testSorted(Real v, Real w)
{
    std::sort(v.begin(), v.end());
    std::sort(w.begin(), w.end());
    It f = v.data(), l = f + v.size(), wf = w.data(), wl = wf + w.size();

    for (int x = -1; x < 12; ++x) {
        SAME_RESULT(lower_bound(f, l, x)); SAME_RESULT(upper_bound(f, l, x));
        SAME_RESULT(binary_search(f, l, x));
        CHECK(ours::equal_range(f, l, x).first == std::equal_range(f, l, x).first);
        CHECK(ours::equal_range(f, l, x).second == std::equal_range(f, l, x).second);
    }
    SAME_RESULT(includes(f, l, wf, wl)); SAME_OUTPUT(merge(f, l, wf, wl, out));
    CHECK(ours::includes(f, l, f, l));
    SAME_OUTPUT(set_union(f, l, wf, wl, out)); SAME_OUTPUT(set_intersection(f, l, wf, wl, out));
    SAME_OUTPUT(set_difference(f, l, wf, wl, out));
    SAME_OUTPUT(set_symmetric_difference(f, l, wf, wl, out));

    Real both = v;
    both.insert(both.end(), w.begin(), w.end());
    ours::inplace_merge(both.data(), both.data() + v.size(), both.data() + both.size());
    CHECK(std::is_sorted(both.begin(), both.end()));
}

void testBigSorts()
{
    // Patterns that are known to be hard for a careless quicksort.
    const int size = 100000;
    for (int pattern = 0; pattern < 6; ++pattern) {
        Real v(size);
        for (int i = 0; i < size; ++i) {
            if (pattern == 0) v[i] = i;
            if (pattern == 1) v[i] = -i;
            if (pattern == 2) v[i] = 7;
            if (pattern == 3) v[i] = i % 3;
            if (pattern == 4) v[i] = i < size / 2 ? i : size - i;
            if (pattern == 5) v[i] = generator();
        }
        Real sorted = v;
        std::sort(sorted.begin(), sorted.end());
        long comparisons = 0;
        Real a = v;
        ours::sort(a.data(), a.data() + size, [&](int x, int y) { ++comparisons; return x < y; });
        CHECK(a == sorted);
        CHECK(comparisons < 60L * size);   // If it were quadratic, it would be 5 billion.
        a = v;
        ours::stable_sort(a.data(), a.data() + size);
        CHECK(a == sorted);
        a = v;
        comparisons = 0;
        ours::nth_element(a.data(), a.data() + size / 3, a.data() + size,
                          [&](int x, int y) { ++comparisons; return x < y; });
        CHECK(a[size / 3] == sorted[size / 3]);
        CHECK(comparisons < 60L * size);
    }
}

// Uses the simplest kind of iterator, to see that we do not ask for more.
struct CountingInput {
    typedef ours::input_iterator_tag iterator_category;
    typedef int value_type;
    typedef std::ptrdiff_t difference_type;
    typedef const int *pointer;
    typedef const int &reference;

    int *current;
    const int &operator*() const { return *current; }
    CountingInput &operator++() { ++*current; return *this; }
    CountingInput operator++(int) { CountingInput old = *this; ++*current; return old; }
    bool operator==(const CountingInput &) const { return *current == 5; }
    bool operator!=(const CountingInput &) const { return *current != 5; }
};

void testIterators()
{
    ours::vector<int> v;
    int number = 0;
    CountingInput input = { &number };
    ours::copy(input, input, ours::back_inserter(v));
    CHECK(v == ours::vector<int>({0, 1, 2, 3, 4}));
    number = 0;
    CHECK(ours::vector<int>(input, input).size() == 5);
    number = 0;
    CHECK(ours::distance(input, input) == 5);

    ours::list<int> l(v.begin(), v.end());
    CHECK(ours::distance(l.begin(), l.end()) == 5 && *ours::next(l.begin(), 2) == 2);
    CHECK(*ours::prev(l.end(), 2) == 3);
    ours::copy(v.begin(), v.end(), ours::front_inserter(l));
    CHECK(l == ours::list<int>({4, 3, 2, 1, 0, 0, 1, 2, 3, 4}));
    ours::copy(v.begin(), v.begin() + 2, ours::inserter(l, ours::next(l.begin())));
    CHECK(l.front() == 4 && *ours::next(l.begin()) == 0 && *ours::next(l.begin(), 2) == 1);
    CHECK(ours::equal(v.rbegin(), v.rend(), l.rend().base()) == false);
    CHECK(*v.rbegin() == 4 && v.rend() - v.rbegin() == 5 && v.rbegin()[1] == 3);
    CHECK(v.rbegin() < v.rend() && *(v.rbegin() + 2) == 2 && v.rbegin().base() == v.end());
    ours::vector<int>::const_reverse_iterator converted = v.rbegin();
    CHECK(converted == v.rbegin());

    ours::forward_list<int> fl = {3, 1, 2};
    CHECK(*ours::max_element(fl.begin(), fl.end()) == 3);
    CHECK(ours::is_permutation(fl.begin(), fl.end(), ours::next(v.begin())));

    int array[3] = {3, 1, 2};
    ours::sort(ours::begin(array), ours::end(array));
    CHECK(array[0] == 1 && array[2] == 3);

    ours::vector<MoveOnly> from(3), to(3);
    from[1].value = 7;
    ours::copy(ours::make_move_iterator(from.begin()), ours::make_move_iterator(from.end()), to.begin());
    CHECK(to[1].value == 7 && from[1].value == -1);
    ours::sort(to.begin(), to.end());
    ours::stable_sort(to.begin(), to.end());
    CHECK(to[2].value == 7);
    CHECK(ours::min({3, 1, 2}) == 1 && ours::max({3, 1, 2}) == 3 && ours::minmax({3, 1, 2}).second == 3);
    CHECK(ours::min(2, 1) == 1 && ours::max(1, 2, ours::greater<int>()) == 1);

    // These come from the real library. Their labels are different from ours,
    // but plain loops do not need labels.
    std::vector<int> real = {5, 6};
    CHECK(ours::vector<int>(real.begin(), real.end()) == ours::vector<int>({5, 6}));
}

// Every order of 4 cards should come up about as often as any other.
void testShuffleIsFair()
{
    int seen[256] = {};
    const int rounds = 48000;
    for (int i = 0; i < rounds; ++i) {
        int cards[] = {0, 1, 2, 3};
        ours::shuffle(cards, cards + 4, generator);
        ++seen[cards[0] * 64 + cards[1] * 16 + cards[2] * 4 + cards[3]];
    }
    int different = 0;
    for (int count : seen) {
        if (count == 0) continue;
        ++different;
        CHECK(count > 1700 && count < 2300);   // On average, it is 2000.
    }
    CHECK(different == 24);

    // This generator only gives 5, 6 and 7, so it needs several calls.
    struct SmallGenerator {
        unsigned min() const { return 5; }
        unsigned max() const { return 7; }
        unsigned operator()() { return 5 + generator() % 3; }
    } small;
    int counts[10] = {};
    for (int i = 0; i < 20000; ++i) ++counts[ours::randomBelow(10, small)];
    for (int count : counts) CHECK(count > 1750 && count < 2250);

    int next = 1;
    int numbers[4] = {};
    CHECK(ours::generate_n(numbers, 3, [&] { return next++; }) == numbers + 3);
    CHECK(numbers[0] == 1 && numbers[2] == 3 && numbers[3] == 0);
}

int main()
{
    for (int round = 0; round < 3000; ++round) {
        int limit = round % 3 == 0 ? 3 : 10;
        Real v = randomNumbers(randomInt(round % 10 == 0 ? 200 : 12), limit);
        Real w = randomNumbers(randomInt(round % 10 == 0 ? 200 : 12), limit);
        testReading(v, w);
        testChanging(v, w);
        testSorting(v);
        testSorted(v, w);
    }
    testBigSorts();
    testIterators();
    testShuffleIsFair();
    // If both are equal, min and max return the first one.
    int first = 1, second = 1;
    CHECK(&ours::min(first, second) == &first && &ours::max(first, second) == &first);

    int numbers[] = {1, 2};
    ours::move_iterator<int *> a(numbers), b(numbers + 1);
    CHECK(a < b && a <= b && a <= a && !(b <= a) && b > a && b >= a && a >= a && !(a >= b) && a != b);
    return finish("algorithm, iterator and numeric");
}
