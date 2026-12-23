// Part of every_member_test.cpp, which includes this file twice. That is why it
// has no include guard. "lib" is the library that is being tested.

Notes notes;
std::string group;

void write(const std::string &text) { notes.push_back(group + ": " + text); }

std::string show(long x) { return std::to_string(x); }
std::string show(long long x) { return std::to_string(x); }
std::string show(int x) { return std::to_string(x); }
std::string show(std::size_t x) { return std::to_string(x); }
std::string show(bool x) { return x ? "true" : "false"; }
std::string show(char x) { return std::string(1, x); }
std::string show(const lib::string &x) { return std::string(x.c_str(), x.size()); }
template<typename A, typename B>
std::string show(const lib::pair<A, B> &x) { return show(x.first) + "=" + show(x.second); }

// Writes down all of these values on one line.
template<typename First>
std::string join(const First &first) { return show(first); }
template<typename First, typename... Rest>
std::string join(const First &first, const Rest &...rest) { return show(first) + " " + join(rest...); }
template<typename... Values>
void note(const Values &...values) { write(join(values...)); }

// For numbers that come from steps that change something. Between { } the steps
// are certain to happen from left to right, and for note(...) they are not.
void noteSteps(std::initializer_list<long long> values)
{
    std::string text;
    for (long long value : values) text += show(value) + " ";
    write(text);
}

template<typename Iterator>
void noteRange(Iterator first, Iterator last)
{
    std::string text;
    for (; first != last; ++first) {
        const typename lib::iterator_traits<Iterator>::value_type value = *first;
        text += show(value) + " ";
    }
    write(text);
}

template<typename Container>
void noteAll(const Container &c) { noteRange(c.begin(), c.end()); }

template<typename Error, typename Function>
void noteError(Function function)
{
    try { function(); write("no error"); } catch (const Error &) { write("error"); }
}

template<typename Container>
void testBackwards(Container &c)
{
    const Container &constant = c;
    noteRange(c.rbegin(), c.rend());
    noteRange(constant.rbegin(), constant.rend());
    noteRange(c.crbegin(), c.crend());
    noteRange(c.cbegin(), c.cend());
}

// Works for vector, deque and list.
template<typename Container>
void testSequence(const char *name)
{
    group = name;
    typedef typename Container::value_type T;
    typedef typename Container::allocator_type Alloc;

    Container c(3);
    noteAll(c);
    c = {T(5), T(6), T(7)};
    testBackwards(c);
    const Container &constant = c;
    note(T(constant.front()), T(constant.back()), T(c.front()), T(c.back()), c.size(), c.empty());
    write(c.max_size() > 1000 ? "big" : "small");
    write(c.get_allocator() == Alloc() ? "same" : "different");
    c.assign({T(1), T(2), T(3), T(4)});
    noteAll(c);
    const T numbers[] = {T(7), T(8), T(9), T(10), T(11)};
    c.assign(numbers, numbers + 5);
    noteAll(c);
    c.assign(2, T(6));
    noteAll(c);
    noteSteps({T(*c.insert(c.begin(), {T(1), T(2), T(3)})), T(*c.insert(c.end(), T(9)))});
    noteSteps({T(*c.insert(lib::next(c.begin()), 2, T(4))), T(*c.insert(c.begin(), T(8)))});
    noteAll(c);
    noteSteps({T(*c.erase(c.begin())), T(*c.erase(lib::next(c.begin()), lib::next(c.begin(), 3)))});
    noteAll(c);
    c.resize(8, T(1)); noteAll(c);
    c.resize(2); noteAll(c);

    const Alloc alloc;
    Container copy(c, alloc), moved(Container(c), alloc), d = {T(1)};
    note(copy == c, moved == c, c != d, c < d, c > d, c <= d, c >= d);
    c.swap(d);
    noteAll(c); noteAll(d);
    swap(c, d);
    noteAll(c); noteAll(d);
    d = lib::move(c);
    noteAll(d);
    d.push_back(T(3)); d.pop_back(); d.clear();
    note(d.empty(), d.size());
}

// Works for vector and deque.
template<typename Container>
void testIndexes(const char *name)
{
    group = name;
    typedef typename Container::value_type T;
    Container c = {T(1), T(0), T(1)};
    const Container &constant = c;
    note(T(c[1]), T(constant[1]), T(c.at(2)), T(constant.at(2)));
    noteError<lib::out_of_range>([&] { c.at(3); });
    noteError<lib::out_of_range>([&] { constant.at(3); });
    c.shrink_to_fit();
    typename Container::iterator a = c.begin(), b = a + 2;
    typename Container::const_iterator d = b;
    note(a < b, a > b, a <= b, a >= b, a == b, a != b, a <= a, a >= a, a < a, a > a, d == b, a < d);
    noteSteps({b - a, T(a[2]), T(*(b - 1)), T(*b--), T(*b), T(*b++), T(*--b), T(*++b), T(*(1 + a))});
    a += 2; note(a == b); a -= 1; note(T(*a));
}

void testVectorBool()
{
    group = "vector<bool>";
    typedef lib::vector<bool> Bits;
    Bits bits(130, true);
    bits.reserve(500);
    note(bits.size(), bits.capacity() >= 500, bool(bits[129]));
    bits.erase(bits.begin() + 5);
    bits.insert(bits.begin() + 64, 3, false);
    bits.resize(140);
    noteAll(bits);
    Bits::swap(bits[0], bits[139]);
    bits[1].flip();
    noteAll(bits);
    bits.flip();
    noteAll(bits);
    note(lib::hash<Bits>()(bits) == lib::hash<Bits>()(Bits(bits)));
    noteError<lib::length_error>([&] { bits.reserve(bits.max_size() + 1); });
}

template<typename List>
void testListMoves(const char *name)
{
    group = name;
    List a = {1, 5, 9}, b = {2, 3, 8};
    a.merge(lib::move(b));
    noteAll(a); noteAll(b);
    a.reverse(); noteAll(a);
    a.sort(); noteAll(a);
    a.sort(lib::greater<int>()); noteAll(a);
    a.remove(5); a.remove_if([](int x) { return x == 9; });
    noteAll(a);
    b = {1, 1, 2, 2, 2};
    b.unique(); noteAll(b);
    b.unique([](int, int) { return true; }); noteAll(b);
}

void testList()
{
    group = "list splice";
    typedef lib::list<int> List;
    List a = {1, 2}, b = {3, 4, 5, 6, 7};
    a.splice(a.begin(), lib::move(b), b.begin());
    a.splice(a.end(), lib::move(b), lib::next(b.begin()), b.end());
    noteAll(a); noteAll(b);
    a.splice(lib::next(a.begin()), lib::move(b));
    noteAll(a); note(a.size(), b.size());
}

void testForwardList()
{
    group = "forward_list";
    typedef lib::forward_list<int> List;
    typedef List::allocator_type Alloc;
    List a(2);
    noteAll(a);
    a.push_front(1);
    const int two = 2;
    a.push_front(two);
    const List &constant = a;
    note(a.front(), constant.front(), a.max_size() > 1000, a.get_allocator() == Alloc());
    noteSteps({*a.insert_after(a.before_begin(), two), *a.insert_after(constant.before_begin(), 7)});
    noteSteps({*a.insert_after(a.cbefore_begin(), {4, 5}), *a.insert_after(a.begin(), 2, 8)});
    noteAll(a);
    noteRange(a.cbegin(), a.cend());
    a.pop_front();
    a.erase_after(a.begin());
    noteAll(a);
    a.erase_after(a.begin(), a.end());
    noteAll(a);

    List b = {5, 6, 7, 8}, c(b, Alloc()), d(lib::move(c));
    noteAll(d);
    a.splice_after(a.before_begin(), lib::move(b), b.begin());
    a.splice_after(a.begin(), lib::move(b), b.begin(), b.end());
    noteAll(a); noteAll(b);
    a.splice_after(a.before_begin(), lib::move(b));
    noteAll(a);
    note(a == d, a != d, a < d, a > d, a <= d, a >= d, a == List(a), List({1}) == List({1, 2}));
    a.swap(d); noteAll(a);
    swap(a, d); noteAll(a);
    a = {3, 2, 1}; noteAll(a);
    d = lib::move(a); noteAll(d);
    d.assign(2, 4); noteAll(d);
    d.assign({1, 2}); noteAll(d);
    d.resize(4, 9); noteAll(d);
    d.resize(1); noteAll(d);
    d.clear(); note(d.empty());
}

// Works for all 8 sorted and unordered containers.
template<typename Container>
void testLookup(Container &c, const typename Container::key_type &key)
{
    const Container &constant = c;
    note(c.count(key), c.find(key) != c.end(), constant.find(key) != constant.end());
    note(lib::distance(c.equal_range(key).first, c.equal_range(key).second));
    note(lib::distance(constant.equal_range(key).first, constant.equal_range(key).second));
}

template<typename Container>
void noteInOrder(const Container &c)
{
    std::vector<std::string> texts;
    for (const typename Container::value_type &x : c) texts.push_back(show(x));
    std::sort(texts.begin(), texts.end());
    std::string all;
    for (const std::string &text : texts) all += text + " ";
    write(all);
}

template<typename Container>
void testAssociative(const char *name, const typename Container::value_type &a,
                     const typename Container::value_type &b,
                     const typename Container::value_type &c, const typename Container::key_type &key)
{
    group = name;
    typedef typename Container::value_type Value;
    typedef typename Container::allocator_type Alloc;
    const Value values[] = {a, b, c, a, b};

    Container x = {c, a, b, a}, empty((Alloc()));
    noteInOrder(x);
    testLookup(x, key);
    note(empty.empty(), empty.size(), x.max_size() > 1000, x.get_allocator() == Alloc());
    empty = {a, c};
    noteInOrder(empty);
    empty.insert(values, values + 5);
    noteInOrder(empty);
    empty.insert({b, b});
    noteInOrder(empty);
    empty.insert(a);
    empty.insert(Value(b));
    empty.insert(empty.begin(), a);
    empty.insert(empty.end(), Value(c));
    empty.emplace(a);
    empty.emplace_hint(empty.begin(), b);
    noteInOrder(empty);
    note(empty.erase(key));
    note(empty.erase(key));
    empty.erase(empty.find(1));   // Not begin(): in an unordered container that can be any of them.
    note(empty.size());
    const Alloc alloc;
    Container range(values, values + 5), copy(range, alloc), moved(Container(range), alloc);
    noteInOrder(range); noteInOrder(copy); noteInOrder(moved);
    note(range == copy, range != copy, range == x, range != x);
    range.swap(empty); noteInOrder(range);
    swap(range, empty); noteInOrder(range);
    range = lib::move(empty); noteInOrder(range);
    range.erase(range.begin(), range.end()); note(range.size());
    copy.clear(); note(copy.empty());
}

template<typename Container>
void testSorted(const char *name, const typename Container::value_type &a,
                const typename Container::value_type &b,
                const typename Container::value_type &c, const typename Container::key_type &key)
{
    testAssociative<Container>(name, a, b, c, key);
    Container x = {c, a, b, a}, y = {b};
    const Container &constant = x;
    testBackwards(x);
    note(*x.lower_bound(key), *constant.lower_bound(key), *x.begin());
    note(lib::distance(x.begin(), x.upper_bound(key)), x.upper_bound(key) == x.end(),
         constant.upper_bound(key) == constant.end());
    note(x < y, x > y, x <= y, x >= y);
    note(x.value_comp()(a, b), x.value_comp()(b, a), x.key_comp()(key, key));
}

template<typename Container>
void testUnordered(const char *name, const typename Container::value_type &a,
                   const typename Container::value_type &b,
                   const typename Container::value_type &c, const typename Container::key_type &key)
{
    testAssociative<Container>(name, a, b, c, key);
    Container x = {c, a, b, a};
    const Container &constant = x;
    const std::size_t bucket = x.bucket(key);
    note(bucket < x.bucket_count(), x.bucket_size(bucket) >= x.count(key), x.max_bucket_count() > 1000);
    std::size_t total = 0;
    for (std::size_t i = 0; i < x.bucket_count(); ++i) {
        total += lib::distance(x.begin(i), x.end(i));
        total += lib::distance(constant.begin(i), constant.end(i));
        total += lib::distance(x.cbegin(i), x.cend(i));
    }
    note(total);
    x.max_load_factor(0.5f);
    x.rehash(100);
    note(x.max_load_factor() == 0.5f, x.bucket_count() >= 100, x.load_factor() <= 0.5f);
    x.reserve(1000);
    note(x.bucket_count() >= 2000, x.key_eq()(key, key), x.hash_function()(key) == x.hash_function()(key));
    noteInOrder(x);
}

// Works for map and unordered_map.
template<typename Map>
void testMapIndexes(const char *name)
{
    group = name;
    Map m;
    const lib::string one = "one";
    m[one] = 1;
    m["two"] = 2;
    ++m[one];
    const Map &constant = m;
    note(m.at("one"), constant.at("two"));
    note(m["three"]);
    note(m.size());
    noteError<lib::out_of_range>([&] { m.at("four"); });
    noteError<lib::out_of_range>([&] { constant.at("four"); });
}

void testArray()
{
    group = "array";
    lib::array<int, 3> a = {{4, 5, 6}}, b = a;
    const lib::array<int, 3> &constant = a;
    testBackwards(a);
    note(a.size(), a.max_size(), a.empty(), a[1], constant[1], a.at(1), constant.at(1));
    note(a.front(), a.back(), constant.front(), constant.back(), a.data()[2], constant.data()[2]);
    noteError<lib::out_of_range>([&] { a.at(3); });
    noteError<lib::out_of_range>([&] { constant.at(3); });
    note(a == b, a != b, a < b, a <= b);
    b.fill(9); noteAll(b);
    a.swap(b); noteAll(a);
    swap(a, b); noteAll(a);
    note(a < b, a > b, a >= b, lib::get<1>(a), lib::get<1>(constant));
    lib::array<int, 0> none;
    note(none.size(), none.empty(), none.begin() == none.end());
}

void testBitset()
{
    group = "bitset";
    lib::bitset<70> a(5), none;
    const lib::bitset<70> &constant = a;
    note(a.test(0), a.test(1), bool(a[2]), constant[2], constant[3], none.none(), a.size());
    a.flip(1).reset(0).set(69).set(2, false);
    note((a >> 1).to_string(), (a << 1).to_string(), a != none, a == none, a.count());
    note((a & none).any(), (a | none).count(), (a ^ a).any(), (~a).count());
    note(none.set().all());
    noteError<lib::out_of_range>([&] { a.flip(70); });
    noteError<lib::out_of_range>([&] { a.set(70); });
    noteError<lib::out_of_range>([&] { a.reset(70); });
    noteError<lib::out_of_range>([&] { a.test(70); });
    noteError<lib::invalid_argument>([] { lib::bitset<4> wrong(lib::string("012")); });
    note(lib::bitset<4>("xyyx", 4, 'x', 'y').to_string(), lib::bitset<4>(lib::string("110101"), 2, 3).to_string());
    a.reset();
    note(a.any(), lib::hash<lib::bitset<70>>()(a) == lib::hash<lib::bitset<70>>()(a));
}

void testAdapters()
{
    group = "stack and queue";
    lib::deque<int> numbers = {1, 2, 3}, one = {1};
    lib::stack<int> s(numbers), s2((lib::deque<int>(one)));
    const lib::stack<int> &constantStack = s;
    note(s.top(), constantStack.top(), s.size(), s < s2, s > s2, s <= s2, s >= s2, s == s2, s != s2);
    s.push(9); s.emplace(8); s.swap(s2); note(s.top(), s2.top());
    swap(s, s2); note(s.top(), s2.top());

    lib::queue<int> q(numbers), q2((lib::deque<int>(one)));
    const lib::queue<int> &constantQueue = q;
    note(q.front(), constantQueue.front(), q.back(), constantQueue.back(), q.size(), q.empty());
    note(q < q2, q > q2, q <= q2, q >= q2, q == q2, q != q2, q <= q, q >= q);
    q.push(9); q.emplace(8); q.swap(q2); note(q.back(), q2.back());
    swap(q, q2); note(q.back(), q2.back());

    typedef lib::priority_queue<int, lib::vector<int>, lib::greater<int>> Smallest;
    const lib::vector<int> values = {4, 2, 7};
    const int more[] = {9, 1};
    const lib::greater<int> isGreater;
    Smallest a(isGreater), b(isGreater, values);
    Smallest c(isGreater, lib::vector<int>(values)), d(more, more + 2, isGreater, values);
    note(a.empty(), b.top(), c.top(), d.top(), d.size());
    a.swap(b); note(a.size(), b.size());
    swap(a, b); note(a.size(), b.size());
}

void testIteratorAdapters()
{
    group = "iterators";
    int numbers[] = {1, 2, 3, 4, 5};
    typedef lib::reverse_iterator<int *> Reverse;
    Reverse r(numbers + 5), none = Reverse();
    none = r;
    noteSteps({*r++, *r, *r--, *r, *++r, *--r, r[2], *(r + 1), *(1 + r)});
    r += 3; note(*r); r -= 2; note(*r, *(r - 1), r - none, r.base() - numbers);
    note(r < none, r > none, r <= none, r >= none, r == none, r != none, r <= r, r >= r);
    typedef lib::move_iterator<int *> Move;
    Move m(numbers), empty = Move();
    empty = m;
    noteSteps({*m++, *m, *m--, *m, *++m, *--m, m[2], *(m + 1), *(1 + m)});
    m += 3; note(*m); m -= 2; note(*m, *(m - 1), m - empty, m.base() - numbers);
    lib::pair<int, int> pairs[] = {{1, 2}, {3, 4}};
    note(lib::reverse_iterator<lib::pair<int, int> *>(pairs + 2)->second);
    note(lib::make_move_iterator(pairs)->first);
}

struct CountingDeleter {
    int *calls;
    template<typename T> void operator()(T *p) const { ++*calls; delete[] p; }
};

void testMemory()
{
    group = "memory";
    int calls = 0;
    const CountingDeleter deleter = {&calls};
    typedef lib::unique_ptr<int[], CountingDeleter> Array;
    {
        Array a(new int[2](), deleter), b(new int[1](), CountingDeleter(deleter)), c(lib::move(a));
        const Array &constant = c;
        c[1] = 5;
        note(a == nullptr, c[1], constant[1], constant.get_deleter().calls == &calls, bool(c));
        c.swap(b); note(calls, c[0], b[1]);
        swap(c, b); note(calls, c[1]);
        b = lib::move(c); note(calls, b[1]);
        int *raw = b.release(); note(calls, raw[1], b == nullptr);
        b.reset(raw); b = nullptr; note(calls);
        b.reset(new int[1]); b.reset(nullptr); note(calls);
        b.reset(new int[1]);
    }
    note(calls);
    lib::unique_ptr<int> empty, alsoEmpty(nullptr);
    lib::unique_ptr<int[]> none, alsoNone(nullptr);
    note(empty == alsoEmpty, none == alsoNone, !none, empty == nullptr);

    int two[2];
    lib::shared_ptr<int> owner(new int(3)), first(owner, two), second(owner, two + 1);
    note(first < second, second < first, first < first, first <= second, first > second, first >= second);
    note(owner.owner_before(first), first == second, first != second, owner.use_count());
    lib::weak_ptr<int> w(owner), v;
    v = w; note(v.expired(), *v.lock()); v.reset(); note(v.expired());
    v.swap(w); note(v.expired(), w.expired());
    swap(v, w); note(v.expired(), w.expired());
    noteError<lib::bad_weak_ptr>([&] { lib::shared_ptr<int> p(v); });

    lib::allocator<int> alloc;
    const int number = 1;
    note(alloc.address(two[1]) - two, alloc.address(number) == &number, alloc == lib::allocator<char>(),
         alloc != lib::allocator<char>());
}

void testString()
{
    group = "string";
    typedef lib::string String;
    typedef String::allocator_type Alloc;
    const Alloc alloc;
    String s;
    s = 'x'; note(s);
    s = {'a', 'b', 'c'}; note(s);
    const String other = "hello world", same = "o w";
    s.assign(other); note(s);
    s.assign(String("moved")); note(s);
    s.assign(other, 6, 3); note(s);
    s.assign(3, 'z'); note(s);
    s.assign({'q', 'r'}); note(s);
    s.assign("abcdef", 4); note(s);
    s.assign(other.begin(), other.begin() + 5); note(s);
    testBackwards(s);
    const String &constant = s;
    note(s.length(), s.empty(), String().empty(), s.max_size() > 1000, s.get_allocator() == Alloc());
    note(constant[1], constant.at(1), constant.front(), constant.back(), s[1], s.at(1), s.front(), s.back());
    noteError<lib::out_of_range>([&] { s.at(5); });
    noteError<lib::out_of_range>([&] { constant.at(5); });
    s.pop_back(); s += 'p'; s += {'!', '?'}; s += "..."; s += other; note(s);
    s.append(other, 2, 3).append(2, 'k').append({'m'}).append("nop", 2).append(same.begin(), same.end()); note(s);
    s.erase(8); note(s);
    s.erase(1, 2); note(s);
    note(*s.erase(s.begin()));
    note(*s.erase(s.begin(), s.begin() + 2));
    note(s);
    s = "0123456789";
    s.insert(2, "abc", 2).insert(3, 2, '-').insert(0, other, 0, 2).insert(1, same).insert(4, "xyz"); note(s);
    note(*s.insert(s.begin(), {'u', 'v'}));
    note(*s.insert(s.begin(), 'w'));
    note(*s.insert(s.begin(), 2, 't'));
    note(*s.insert(s.end(), same.begin(), same.end()));
    note(s);
    s = "0123456789";
    s.replace(s.begin(), s.begin() + 1, "zero").replace(s.begin(), s.begin() + 1, "ZZZ", 2); note(s);
    s.replace(s.begin(), s.begin() + 2, 3, '*').replace(s.begin(), s.begin() + 1, same); note(s);
    s.replace(s.begin(), s.begin() + 2, other.begin(), other.end()); note(s);
    s.replace(1, 3, other).replace(1, 3, other, 1, 2).replace(0, 1, "abc").replace(0, 2, 4, 'e'); note(s);
    note(other.find(same), other.find("o", 5), other.find('o', 5), other.find("wx", 0, 1), other.find("zz"));
    note(other.rfind(same), other.rfind("o", 5), other.rfind('o'), other.rfind("lx", 5, 1), other.rfind("zz"));
    note(other.find_first_of(same), other.find_first_of("wr"), other.find_first_of('w'), other.find_first_of('z'));
    note(other.find_last_of(same), other.find_last_of("eh"), other.find_last_of('l', 5), other.find_last_of('z'));
    note(other.find_first_not_of(String("eh")), other.find_first_not_of("hel"), other.find_first_not_of('h'));
    note(other.find_last_not_of(String("ld")), other.find_last_not_of("dlr"), other.find_last_not_of('d'));
    note(other.compare(4, 3, same) == 0, other.compare(4, 3, "o w") == 0, other.compare(same) < 0,
         other.compare(0, 2, "hex", 2) == 0, other.compare(4, 2, same, 0, 2) == 0, other.compare("hello") > 0);
    note(other.substr(6), other.substr(3, 4), String(other, 6), String(other, 1, 3), String("text", 2));
    char buffer[4] = {};
    note(other.copy(buffer, 3, 6));
    note(String(buffer));
    note(other + same, other + "x", other + 'x', "x" + other, 'x' + other, String("a") + String("b"));
    note(String("a") + other, other + String("a"), String("a") + "b", String("a") + 'b', "a" + String("b"), 'a' + String("b"));
    note(other == same, other != same, other < same, other > same, other <= same, other >= same);
    note(other == "a", other != "a", other < "z", other > "z", other <= "z", other >= "z");
    note("a" == other, "a" != other, "z" < other, "z" > other, "z" <= other, "z" >= other);
    String longText(100, 'l'), copy(longText, alloc), moved(String(longText), alloc);
    note(copy, moved);
    copy.swap(s); note(copy, s);
    swap(copy, s); note(copy, s);
    s.reserve(200); note(s.capacity() >= 200); s.shrink_to_fit(); s.resize(3); note(s); s.resize(5, 'r'); note(s);
    note(lib::hash<String>()(s) == lib::hash<String>()(String(s)));
}

void testPairAndTuple()
{
    group = "pair and tuple";
    typedef lib::pair<lib::string, int> Pair;
    Pair a, b("b", 2), c;
    c = b; note(c.first, c.second, a.first, a.second);
    c = Pair("c", 3); note(c.first, c.second);
    swap(b, c); note(b.first, c.first);
    c.swap(b); note(b.first, c.first);
    c = lib::make_pair("d", 4); note(c.first, c.second);
    typedef lib::tuple<lib::string, int, char> Tuple;
    Tuple x, y("y", 1, 'y'), z;
    z = y; note(lib::get<0>(z), lib::get<1>(z), lib::get<2>(z), lib::get<1>(x));
    z = Tuple("z", 2, 'z'); note(lib::get<0>(z), lib::get<0>(Tuple(z)));
    swap(y, z); note(lib::get<0>(z)); z.swap(y); note(lib::get<0>(z));
    note(y == z, y != z, y < z, y > z, y <= z, y >= z);
    lib::string text; int number = 0;
    lib::tie(text, number, lib::ignore) = z; note(text, number);
    lib::tie(text, number) = b; note(text, number);
}

void testErrors()
{
    group = "errors";
    const lib::string text = "message";
    note(lib::string(lib::logic_error(text).what()), lib::string(lib::runtime_error("why").what()));
    note(lib::string(lib::domain_error(text).what()), lib::string(lib::range_error("why").what()));
    note(lib::string(lib::underflow_error(text).what()), lib::string(lib::invalid_argument("why").what()));
    note(lib::string(lib::bad_function_call().what()).empty(), lib::string(lib::bad_weak_ptr().what()));
    noteError<lib::bad_function_call>([] { lib::function<void()>()(); });
}

template<typename Container>
void testEqualOnes(const char *name)
{
    group = name;
    const Container a = {1, 2}, b = {1, 2};
    note(a == b, a != b, a < b, a > b, a <= b, a >= b);
}

struct Oops { };

// Compares or hashes numbers, but refuses to do it with 13.
struct AfraidOf13 {
    static void look(int x) { if (x == 13) throw Oops(); }
    bool operator()(int a, int b) const { look(a); look(b); return a < b; }
    std::size_t operator()(int x) const { look(x); return x; }
};

// An allocator that never has any memory.
template<typename T>
struct ThrowingAlways {
    typedef T value_type;
    ThrowingAlways() { }
    template<typename U> ThrowingAlways(const ThrowingAlways<U> &) { }
    T *allocate(std::size_t) { throw Oops(); }
    void deallocate(T *, std::size_t) { }
};

void testExceptions()
{
    group = "exceptions";
    lib::set<int, AfraidOf13> sorted = {1, 2};
    lib::multiset<int, AfraidOf13> sortedMany = {1, 2};
    lib::unordered_set<int, AfraidOf13> unordered = {1, 2};
    noteError<Oops>([&] { sorted.insert(13); });
    noteError<Oops>([&] { sorted.emplace(13); });
    noteError<Oops>([&] { sortedMany.emplace(13); });
    noteError<Oops>([&] { sortedMany.emplace_hint(sortedMany.begin(), 13); });
    noteError<Oops>([&] { unordered.insert(13); });
    noteError<Oops>([&] { unordered.emplace(13); });
    note(sorted.size(), sortedMany.size(), unordered.size(), sorted.count(2), unordered.count(2));

    // If there is no memory to count the owners, the object still gets deleted.
    int calls = 0;
    const CountingDeleter deleter = {&calls};
    noteError<Oops>([&] { lib::shared_ptr<int> p(new int[1], deleter, ThrowingAlways<int>()); });
    note(calls);
}

void testNumbers()
{
    group = "numbers";
    note(lib::stoi("2147483647"), lib::stoi("-2147483648"), lib::stoi(L"2147483647"), lib::stoi(L"-2147483648"));
    noteError<lib::out_of_range>([] { lib::stoi("-2147483649"); });
    noteError<lib::out_of_range>([] { lib::stoi(L"2147483648"); });
    note(lib::to_string(0), lib::to_string(-1), lib::to_string(-2147483647 - 1), lib::to_string(1.5));
    const lib::hash<double> hashDouble;
    note(hashDouble(0.0) == hashDouble(-0.0), hashDouble(1.5) == hashDouble(1.5), hashDouble(1.5) == hashDouble(2.5));
}

Notes allNotes()
{
    typedef lib::pair<const int, int> IntPair;
    const IntPair p1(1, 10), p2(2, 20), p3(3, 30);

    testSequence<lib::vector<int>>("vector");
    testSequence<lib::vector<bool>>("vector<bool>");
    testSequence<lib::deque<int>>("deque");
    testSequence<lib::list<int>>("list");
    testIndexes<lib::vector<int>>("vector");
    testIndexes<lib::vector<bool>>("vector<bool>");
    testIndexes<lib::deque<int>>("deque");
    testVectorBool();
    testListMoves<lib::list<int>>("list");
    testListMoves<lib::forward_list<int>>("forward_list");
    testList();
    testForwardList();
    testSorted<lib::set<int>>("set", 1, 2, 3, 2);
    testSorted<lib::multiset<int>>("multiset", 1, 2, 3, 2);
    testSorted<lib::map<int, int>>("map", p1, p2, p3, 2);
    testSorted<lib::multimap<int, int>>("multimap", p1, p2, p3, 2);
    testUnordered<lib::unordered_set<int>>("unordered_set", 1, 2, 3, 2);
    testUnordered<lib::unordered_multiset<int>>("unordered_multiset", 1, 2, 3, 2);
    testUnordered<lib::unordered_map<int, int>>("unordered_map", p1, p2, p3, 2);
    testUnordered<lib::unordered_multimap<int, int>>("unordered_multimap", p1, p2, p3, 2);
    testMapIndexes<lib::map<lib::string, int>>("map");
    testMapIndexes<lib::unordered_map<lib::string, int>>("unordered_map");
    testArray();
    testBitset();
    testAdapters();
    testIteratorAdapters();
    testMemory();
    testString();
    testPairAndTuple();
    testErrors();
    testEqualOnes<lib::vector<int>>("equal ones: vector");
    testEqualOnes<lib::deque<int>>("equal ones: deque");
    testEqualOnes<lib::list<int>>("equal ones: list");
    testEqualOnes<lib::forward_list<int>>("equal ones: forward_list");
    testEqualOnes<lib::set<int>>("equal ones: set");
    testEqualOnes<lib::multiset<int>>("equal ones: multiset");
    testExceptions();
    testNumbers();
    return notes;
}
