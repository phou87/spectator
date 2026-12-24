// Tests for array, bitset, stack, queue and priority_queue.

#include <spectator/array>
#include <spectator/bitset>
#include <spectator/functional>
#include <spectator/list>
#include <spectator/queue>
#include <spectator/stack>
#include <spectator/unordered_set>
#include <bitset>
#include <random>
#include <string>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

std::mt19937 generator(3);

template<int Size>
void testBitset()
{
    ours::bitset<Size> a, c;
    std::bitset<Size> b, d;
    for (int step = 0; step < 2000; ++step) {
        int i = generator() % (Size + 5);
        switch (generator() % 10) {
        case 0: a.flip(); b.flip(); break;
        case 1: a <<= i; b <<= i; break;
        case 2: a >>= i; b >>= i; break;
        case 3: c = a; d = b; break;
        case 4: a ^= c; b ^= d; break;
        case 5: a = (a | c) & ~(c << 1); b = (b | d) & ~(d << 1); break;
        default: if (i < Size) { a.set(i); b.set(i); a[i / 2].flip(); b[i / 2].flip(); } break;
        }
        CHECK(std::string(a.to_string().c_str()) == b.to_string());
        CHECK(a.count() == b.count() && a.any() == b.any() && a.none() == b.none() && a.all() == b.all());
        CHECK((a == c) == (b == d));
        CHECK(ours::bitset<Size>(a.to_string()) == a && ours::bitset<Size>(b.to_string().c_str()) == a);
        if (Size <= 64) CHECK(a.to_ullong() == b.to_ullong() && ours::bitset<Size>(a.to_ullong()) == a);
    }
    a.set();
    CHECK(a.all() && a.count() == Size && a.reset().none() && a.size() == Size);
    CHECK_THROWS(ours::out_of_range, a.test(Size));
}

int main()
{
    testBitset<1>(); testBitset<7>(); testBitset<64>(); testBitset<65>(); testBitset<200>();
    CHECK(ours::bitset<4>("1101")[0] && !ours::bitset<4>("1101")[1] && ours::bitset<8>("110").to_ulong() == 6);
    CHECK(ours::bitset<3>("101111").to_string() == "101" && ours::bitset<4>(255).count() == 4);
    CHECK(ours::bitset<4>(ours::string("xxoo"), 1, 3, 'o', 'x').to_ulong() == 4);
    CHECK_THROWS(ours::invalid_argument, ours::bitset<4>("102"));
    CHECK(ours::bitset<4>(ours::string("11"), 2).none());
    CHECK_THROWS(ours::out_of_range, ours::bitset<4>(ours::string("11"), 3));
    CHECK_THROWS(ours::overflow_error, (ours::bitset<65>(1) << 64).to_ulong());
    ours::unordered_set<ours::bitset<70>> bits = {ours::bitset<70>(1), ours::bitset<70>(1), ours::bitset<70>(2)};
    CHECK(bits.size() == 2);

    ours::array<int, 3> a = {{1, 2, 3}}, b = a;
    CHECK(a == b && a.size() == 3 && a.back() == 3 && a[1] == 2 && a.at(2) == 3 && !a.empty());
    b.fill(9);
    swap(a, b);
    CHECK(a.front() == 9 && b < a && ours::get<1>(b) == 2 && *a.rbegin() == 9 && b.end() - b.begin() == 3);
    CHECK_THROWS(ours::out_of_range, a.at(3));
    CHECK((ours::array<int, 0>().empty()) && (ours::tuple_size<ours::array<int, 5>>::value == 5));

    ours::stack<int> s;
    ours::queue<int, ours::list<int>> q;
    ours::priority_queue<int> largestFirst;
    ours::priority_queue<int, ours::vector<int>, ours::greater<int>> smallestFirst;
    for (int x : {3, 1, 4, 1, 5}) { s.push(x); q.push(x); largestFirst.push(x); smallestFirst.emplace(x); }
    ours::string order;
    for (; !s.empty(); s.pop()) order += ours::to_string(s.top());
    for (; !q.empty(); q.pop()) order += ours::to_string(q.front());
    for (; !largestFirst.empty(); largestFirst.pop()) order += ours::to_string(largestFirst.top());
    for (; !smallestFirst.empty(); smallestFirst.pop()) order += ours::to_string(smallestFirst.top());
    CHECK(order == "51413" "31415" "54311" "11345");
    ours::stack<int> s2(ours::deque<int>({1, 2}));
    CHECK(s2.size() == 2 && s2.top() == 2 && s < s2 && s != s2);
    int values[] = {2, 9, 4};
    ours::priority_queue<int> fromRange(values, values + 3);
    CHECK(fromRange.top() == 9 && fromRange.size() == 3);
    ours::priority_queue<MoveOnly> onlyMoves;
    onlyMoves.push(MoveOnly(1));
    onlyMoves.push(MoveOnly(2));
    CHECK(onlyMoves.top().value == 2);

    // Comparing queues, and numbers that are too big for one word of a bitset.
    ours::queue<int> q1, q2;
    q1.push(1); q2.push(1);
    CHECK(q1 == q2 && !(q1 != q2) && q1 <= q2 && !(q1 < q2));
    q2.push(2);
    CHECK(q1 != q2 && !(q1 == q2) && q1 < q2 && q2 > q1 && q2 >= q1);
    ours::bitset<200> wide(6);
    CHECK(wide.to_ullong() == 6 && wide.to_ulong() == 6);
    wide.set(199);
    CHECK_THROWS(ours::overflow_error, wide.to_ullong());

    return finish("array, bitset, stack and queue");
}
