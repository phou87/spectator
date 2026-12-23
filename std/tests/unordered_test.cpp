// Tests for the unordered containers, by doing the same random things to ours
// and to the real ones.

#include <spectator/string>
#include <spectator/unordered_map>
#include <spectator/unordered_set>
#include <spectator/vector>
#include <algorithm>
#include <random>
#include <unordered_set>
#include <vector>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

std::mt19937 generator(99);
int randomInt(int limit) { return generator() % limit; }

template<typename Container>
std::vector<int> sortedValues(const Container &c)
{
    std::vector<int> result;
    for (const Tracked &t : c) result.push_back(t.value);
    std::sort(result.begin(), result.end());
    return result;
}

// Goes through all the buckets, and checks that everything is where it belongs.
template<typename Container>
void checkBuckets(const Container &c)
{
    std::size_t total = 0;
    for (std::size_t i = 0; i < c.bucket_count(); ++i) {
        std::size_t count = 0;
        for (auto it = c.begin(i); it != c.end(i); ++it, ++count) CHECK(c.bucket(*it) == i);
        CHECK(count == c.bucket_size(i));
        total += count;
    }
    CHECK(total == c.size() && c.load_factor() <= c.max_load_factor());
}

template<typename Result> bool wasAdded(const ours::pair<Result, bool> &result) { return result.second; }
template<typename Result> bool wasAdded(const std::pair<Result, bool> &result) { return result.second; }
template<typename Iterator> bool wasAdded(Iterator) { return true; }

template<typename Ours, typename Real>
void testSet()
{
    typedef typename Ours::allocator_type Alloc;
    {
        Ours a((Alloc(1))), other((Alloc(2)));
        Real b, realOther;
        for (int step = 0; step < 8000; ++step) {
            int x = randomInt(step % 2000 < 1000 ? 40 : 1000);
            switch (randomInt(12)) {
            case 0: case 1: case 2: CHECK(wasAdded(a.insert(Tracked(x))) == wasAdded(b.insert(Tracked(x)))); break;
            case 3: { Tracked t(x); CHECK(wasAdded(a.insert(t)) == wasAdded(b.insert(t))); break; }
            case 4: CHECK(wasAdded(a.emplace(x)) == wasAdded(b.emplace(x))); break;
            case 5: CHECK(a.insert(a.begin(), Tracked(x))->value == x); b.insert(Tracked(x)); break;
            case 6: CHECK(a.erase(Tracked(x)) == b.erase(Tracked(x))); break;
            case 7: if (b.count(x) > 0) { a.erase(a.find(x)); b.erase(b.find(x)); } break;
            case 8: if (randomInt(10) == 0) { a.rehash(randomInt(500)); } break;
            case 9: if (randomInt(10) == 0) { other = a; realOther = b; } break;
            case 10:
                if (randomInt(10) == 0) {
                    Ours third(a, Alloc(3)), moved(ours::move(third));
                    CHECK(moved == a && third.empty() && third.find(x) == third.end());
                    third.insert(Tracked(1));   // It must still work after it was moved from.
                    other = ours::move(moved); realOther = b;
                    CHECK(moved.empty());
                    Ours fourth(ours::move(other), Alloc(4));
                    CHECK(fourth == a && other.empty());
                    checkBuckets(fourth);
                    other = fourth;
                }
                break;
            case 11:
                if (Ours::allocator_type::propagate_on_container_swap::value) { a.swap(other); b.swap(realOther); }
                break;
            }
            CHECK(a.count(x) == b.count(x) && (a.find(x) == a.end()) == (b.find(x) == b.end()));
            CHECK(a.size() == b.size());
            if (step % 20 == 0) {
                CHECK(sortedValues(a) == sortedValues(b) && sortedValues(other) == sortedValues(realOther));
                CHECK((a == other) == (b == realOther));
                checkBuckets(a);
            }
        }
    }
    CHECK(Tracked::alive == 0 && AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0);
}

struct RealHash { std::size_t operator()(const Tracked &t) const { return t.value; } };

void testExceptions()
{
    for (int operation = 0; operation < 3; ++operation) {
        for (int moment = 0; moment < 100; ++moment) {
            bool hasThrown = false;
            {
                ours::unordered_set<Tracked, TrackedHash> a;
                for (int i = 0; i < 20; ++i) a.emplace(i);
                Tracked::copiesUntilThrow = moment;
                try {
                    if (operation == 0) ours::unordered_set<Tracked, TrackedHash> copy(a);
                    if (operation == 1) { ours::unordered_set<Tracked, TrackedHash> copy; copy = a; }
                    if (operation == 2) for (int i = 0; i < 40; ++i) a.insert(Tracked(i));
                } catch (int) { hasThrown = true; }
                Tracked::copiesUntilThrow = -1;
                CHECK(Tracked::alive == int(a.size()));
                checkBuckets(a);
            }
            CHECK(Tracked::alive == 0);
            if (!hasThrown) break;
        }
    }
}

void testMap()
{
    ours::unordered_map<ours::string, int> m = {{"b", 2}, {"a", 1}, {"b", 99}};
    CHECK(m.size() == 2 && m["b"] == 2 && m["new"] == 0 && m.size() == 3);
    CHECK_THROWS(ours::out_of_range, m.at("zzz"));
    CHECK(m.insert(ours::make_pair("a", 5)).second == false && m.at("a") == 1);
    CHECK(m.emplace("f", 6).second && m.at("f") == 6);
    ours::string key = "k";
    m[ours::move(key)] = 11;
    CHECK(m.at("k") == 11);
    ours::unordered_map<ours::string, int> copy = m;
    CHECK(copy == m);
    copy["a"] = 100;
    CHECK(copy != m && copy.at("a") == 100 && m.at("a") == 1);

    ours::unordered_map<int, MoveOnly> onlyMoves;
    for (int i = 0; i < 100; ++i) onlyMoves[i] = MoveOnly(i * 2);
    for (int i = 0; i < 100; ++i) CHECK(onlyMoves.at(i).value == i * 2);

    m.clear();
    CHECK(m.empty() && m.find("a") == m.end());
    m.reserve(1000);
    std::size_t buckets = m.bucket_count();
    for (int i = 0; i < 1000; ++i) m[ours::to_string(i)] = i;
    CHECK(m.bucket_count() == buckets && buckets >= 1000 && m.at("567") == 567);
    m.max_load_factor(4);
    m.rehash(0);
    CHECK(m.bucket_count() < 300 && m.at("567") == 567);

    // Iterators must keep working when the table gets bigger.
    ours::unordered_set<int> s = {1};
    ours::unordered_set<int>::iterator one = s.begin();
    for (int i = 2; i < 1000; ++i) s.insert(i);
    CHECK(*one == 1 && s.find(1) == one);
    for (auto it = s.begin(); it != s.end(); ) { if (*it % 2 == 0) it = s.erase(it); else ++it; }
    CHECK(s.size() == 500);

    // Equal keys keep their order when the table is rehashed.
    ours::unordered_multimap<int, int> multi;
    for (int i = 0; i < 50; ++i) multi.emplace(i % 3, i);
    std::vector<int> before, after;
    for (auto r = multi.equal_range(1); r.first != r.second; ++r.first) before.push_back(r.first->second);
    multi.rehash(1000);
    for (auto r = multi.equal_range(1); r.first != r.second; ++r.first) after.push_back(r.first->second);
    CHECK(before == after && before.size() == 17 && multi.erase(1) == 17 && multi.count(1) == 0);

    ours::hash<double> hashDouble;
    CHECK(hashDouble(0.0) == hashDouble(-0.0));
    CHECK(ours::nextPrime(0) == 2 && ours::nextPrime(9) == 11 && ours::nextPrime(25) == 29);
}

int main()
{
    testSet<ours::unordered_set<Tracked, TrackedHash, ours::equal_to<Tracked>, NumberedAllocator<Tracked, false>>,
            std::unordered_set<Tracked, RealHash>>();
    testSet<ours::unordered_set<Tracked, TrackedHash, ours::equal_to<Tracked>, NumberedAllocator<Tracked, true>>,
            std::unordered_set<Tracked, RealHash>>();
    testSet<ours::unordered_multiset<Tracked, TrackedHash, ours::equal_to<Tracked>, NumberedAllocator<Tracked, false>>,
            std::unordered_multiset<Tracked, RealHash>>();
    testSet<ours::unordered_multiset<Tracked, TrackedHash, ours::equal_to<Tracked>, NumberedAllocator<Tracked, true>>,
            std::unordered_multiset<Tracked, RealHash>>();
    testExceptions();
    testMap();
    CHECK(Tracked::alive == 0);
    return finish("unordered_set and unordered_map");
}
