#include <spectator/functional>
#include <spectator/string>
#include <spectator/tuple>
#include <spectator/utility>
#include <type_traits>
#include "check.h"
#include "test_types.h"

using namespace spectator;

struct MayThrowOnMove { MayThrowOnMove(const MayThrowOnMove &); MayThrowOnMove(MayThrowOnMove &&); };

struct TwoNumbers {
    int sum;
    TwoNumbers() : sum(-1) { }
    TwoNumbers(int a, int b) : sum(a + b) { }
    TwoNumbers(const TwoNumbers &) = delete;
};

void testMoveAndSwap()
{
    MoveOnly a(1), b(2);
    spectator::swap(a, b);
    CHECK(a.value == 2 && b.value == 1);
    MoveOnly c = spectator::move(a);
    CHECK(c.value == 2 && a.value == -1);

    int x[2][2] = {{1, 2}, {3, 4}}, y[2][2] = {{5, 6}, {7, 8}};
    spectator::swap(x, y);
    CHECK(x[0][0] == 5 && x[1][1] == 8 && y[0][1] == 2);

    int n = 1;
    CHECK(std::is_same<decltype(spectator::forward<int &>(n)), int &>::value);
    CHECK(std::is_same<decltype(spectator::forward<int>(n)), int &&>::value);
    CHECK(std::is_same<decltype(move_if_noexcept(declval<MayThrowOnMove &>())), const MayThrowOnMove &>::value);
    CHECK(std::is_same<decltype(move_if_noexcept(declval<MoveOnly &>())), MoveOnly &&>::value);
}

void testPair()
{
    pair<int, string> p(1, "one");
    pair<long, string> q = p;
    CHECK(q.first == 1 && q.second == "one");
    q = make_pair(2, "two");
    CHECK(q.first == 2 && q.second == "two");
    pair<int, string> two(2, "two");
    CHECK(p < two && p <= two && !(p > two) && p != two && two >= p && !(p == two));
    CHECK(make_pair(1, 2) < make_pair(1, 3));
    pair<int, string> r(3, "three");
    swap(p, r);
    CHECK(p.first == 3 && r.second == "one");

    pair<int, MoveOnly> m(1, MoveOnly(5));
    pair<int, MoveOnly> m2(spectator::move(m));
    CHECK(m2.second.value == 5 && m.second.value == -1);
    pair<int *, int> withNull(nullptr, 0);
    CHECK(withNull.first == nullptr);

    pair<TwoNumbers, TwoNumbers> built(piecewise_construct, forward_as_tuple(3, 4), make_tuple());
    CHECK(built.first.sum == 7 && built.second.sum == -1);

    int n = 1;
    auto withReference = make_pair(ref(n), 2);
    withReference.first = 10;
    CHECK(n == 10);
    int a = 1, b = 2;
    pair<int &, int &> references(a, b), others(b, a);
    references = pair<int, int>(5, 6);
    CHECK(a == 5 && b == 6);
    CHECK(get<0>(make_pair(7, 8)) == 7 && get<1>(p) == "three");
    CHECK(tuple_size<pair<int, int>>::value == 2);
}

void testTuple()
{
    tuple<> empty, empty2;
    CHECK(empty == empty2 && !(empty < empty2));

    tuple<int, string, double> t(1, "x", 2.5);
    CHECK(get<0>(t) == 1 && get<1>(t) == "x" && get<2>(t) == 2.5);
    get<0>(t) = 5;
    const tuple<int, string, double> copy = t;
    CHECK(get<0>(copy) == 5 && copy == t);
    tuple<long, string, float> converted = t;
    CHECK(get<0>(converted) == 5 && converted == t);
    get<2>(t) = 9;
    CHECK(copy < t && copy != t && t >= copy);

    int i; string s;
    tie(i, s, ignore) = t;
    CHECK(i == 5 && s == "x");
    tuple<int, string> fromPair = make_pair(3, "three");
    CHECK(get<1>(fromPair) == "three");
    fromPair = make_pair(4, "four");
    CHECK(get<0>(fromPair) == 4);

    tuple<MoveOnly> single(MoveOnly(3));
    tuple<MoveOnly> moved(spectator::move(single));
    CHECK(get<0>(moved).value == 3 && get<0>(single).value == -1);
    MoveOnly out = get<0>(spectator::move(moved));
    CHECK(out.value == 3);

    tuple<int, int> a(1, 2), b(3, 4);
    swap(a, b);
    CHECK(get<0>(a) == 3 && get<1>(b) == 2);

    auto big = tuple_cat(make_tuple(1, 'c'), tuple<>(), make_pair(2.5, string("s")), make_tuple(MoveOnly(6)));
    CHECK(tuple_size<decltype(big)>::value == 5);
    CHECK(get<0>(big) == 1 && get<1>(big) == 'c' && get<2>(big) == 2.5 && get<3>(big) == "s");
    CHECK(get<4>(big).value == 6);
    CHECK(tuple_cat() == tuple<>());

    int n = 1;
    get<0>(make_tuple(ref(n), 1)) = 8;
    CHECK(n == 8);
    CHECK(std::is_same<tuple_element<1, const tuple<int, char>>::type, const char>::value);
    CHECK(std::is_same<decltype(forward_as_tuple(n, 1)), tuple<int &, int &&>>::value);
}

int main()
{
    testMoveAndSwap();
    testPair();
    testTuple();
    return finish("utility and tuple");
}
