#include <spectator/functional>
#include <spectator/memory>
#include <spectator/string>
#include <spectator/vector>
#include <type_traits>
#include "check.h"
#include "test_types.h"

using namespace spectator;
using namespace spectator::placeholders;

int divide(int a, int b) { return a / b; }
int overloaded(int x) { return x; }

struct Counter {
    int count = 0;
    int add(int n) { return count += n; }
    int get() const { return count; }
};

struct BigCallable {
    Tracked tracked;
    char bytes[200];
    int operator()(int x) const { return tracked.value + x; }
};

void testFunction()
{
    function<int(int, int)> f = divide, g;
    CHECK(f && !g && f(10, 2) == 5 && g == nullptr);
    CHECK_THROWS(bad_function_call, g(1, 2));
    g = [](int a, int b) { return a * b; };
    CHECK(g(3, 4) == 12);
    swap(f, g);
    CHECK(f(3, 4) == 12 && g(9, 3) == 3);
    CHECK(*g.target<int (*)(int, int)>() == divide && g.target<int>() == nullptr);
    CHECK(g.target_type() == typeid(int (*)(int, int)) && function<void()>().target_type() == typeid(void));

    {
        BigCallable big;
        big.tracked.value = 100;
        function<int(int)> a = big, b = a, c = spectator::move(a);
        CHECK(b(1) == 101 && c(2) == 102 && !a && Tracked::alive == 3);
        b = nullptr;
        CHECK(Tracked::alive == 2 && !b);
        c = overloaded;
        CHECK(c(5) == 5);
        b = ref(big);
        CHECK(b(1) == 101 && Tracked::alive == 1);
    }
    CHECK(Tracked::alive == 0);

    Counter counter;
    function<int(Counter &, int)> add = &Counter::add;
    function<int(const Counter *)> get = &Counter::get;
    function<int &(Counter &)> count = &Counter::count;
    add(counter, 5);
    count(counter) += 2;
    CHECK(get(&counter) == 7);

    int calls = 0;
    function<void()> ignoresResult = [&calls]() { return ++calls; };
    ignoresResult();
    CHECK(calls == 1);
    function<int()> keepsState = [calls]() mutable { return ++calls; };
    keepsState();
    CHECK(keepsState() == 3 && calls == 1);

    int (*nothing)(int) = nullptr;
    CHECK(!function<int(int)>(nothing) && !function<long(int)>(function<int(int)>()));
    CHECK(!std::is_constructible<function<int(int)>, int>::value);
    CHECK(!std::is_constructible<function<int()>, function<void()>>::value);
    function<int(MoveOnly)> takesMoveOnly = [](MoveOnly m) { return m.value; };
    CHECK(takesMoveOnly(MoveOnly(6)) == 6);
    function<string(const string &)> twice = [](const string &s) { return s + s; };
    CHECK(twice("ab") == "abab");
}

void testBind()
{
    CHECK(bind(divide, 20, 4)() == 5);
    CHECK(bind(divide, _1, 2)(10) == 5 && bind(divide, _2, _1)(2, 10) == 5);
    CHECK(bind(divide, _1, 2)(10, "ignored") == 5);
    CHECK(bind(divide, bind(divide, _1, 2), _2)(20, 5) == 2);   // One bind inside another.
    CHECK((std::is_same<decltype(bind<double>(divide, 1, 1)()), double>::value));

    Counter counter;
    bind(&Counter::add, &counter, _1)(3);
    bind(&Counter::add, ref(counter), 4)();
    CHECK(counter.count == 7);
    bind(&Counter::add, counter, 100)();   // This changes a copy.
    CHECK(counter.count == 7 && bind(&Counter::count, _1)(counter) == 7);

    int n = 1;
    auto change = [](int &x) { ++x; };
    bind(change, n)();
    CHECK(n == 1);
    bind(change, ref(n))();
    bind(change, _1)(n);
    CHECK(n == 3);

    const auto constant = bind(divide, _1, 3);
    function<int(int)> stored = constant;
    CHECK(constant(9) == 3 && stored(12) == 4);
    CHECK(bind([](MoveOnly m) { return m.value; }, _1)(MoveOnly(5)) == 5);
    CHECK(is_bind_expression<decltype(bind(divide, 1, 2))>::value && is_placeholder<decltype(_3)>::value == 3);

    shared_ptr<Counter> shared = make_shared<Counter>(counter);
    CHECK(mem_fn(&Counter::get)(counter) == 7 && mem_fn(&Counter::get)(&counter) == 7);
    CHECK(mem_fn(&Counter::add)(shared, 1) == 8 && mem_fn(&Counter::count)(shared) == 8);
}

void testReferenceWrapper()
{
    int a = 1, b = 2;
    reference_wrapper<int> r = a;
    r.get() = 5;
    CHECK(a == 5 && r + 1 == 6);
    r = b;   // This makes it refer to b, and does not change a.
    r.get() = 6;
    CHECK(a == 5 && b == 6);
    vector<reference_wrapper<int>> v = {a, b};
    for (int &x : v) ++x;
    CHECK(a == 6 && b == 7 && cref(a) == 6 && ref(ref(a)).get() == 6);
    CHECK(ref(divide)(8, 2) == 4);
}

void testOperators()
{
    CHECK(plus<int>()(1, 2) == 3 && minus<int>()(1, 2) == -1 && multiplies<int>()(3, 2) == 6);
    CHECK(divides<int>()(6, 2) == 3 && modulus<int>()(7, 4) == 3 && negate<int>()(1) == -1);
    CHECK(equal_to<int>()(1, 1) && not_equal_to<int>()(1, 2) && less<int>()(1, 2) && greater<int>()(2, 1));
    CHECK(less_equal<int>()(1, 1) && greater_equal<int>()(1, 1) && !less<int>()(1, 1));
    CHECK(logical_and<bool>()(true, true) && logical_or<bool>()(false, true) && logical_not<bool>()(false));
    CHECK(bit_and<int>()(6, 3) == 2 && bit_or<int>()(6, 3) == 7 && bit_xor<int>()(6, 3) == 5);
    CHECK(not2(less<int>())(2, 1) && !not1(logical_not<bool>())(false));
}

int main()
{
    testFunction();
    testBind();
    testReferenceWrapper();
    testOperators();
    CHECK(Tracked::alive == 0);
    return finish("functional");
}
