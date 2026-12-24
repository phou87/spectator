// Tests for set, multiset, map and multimap, by doing the same random things to
// ours and to the real ones.

#include <spectator/functional>
#include <spectator/map>
#include <spectator/memory>
#include <spectator/set>
#include <spectator/string>
#include <map>
#include <random>
#include <set>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

std::mt19937 generator(7);
int randomInt(int limit) { return generator() % limit; }

// Checks that the heights in a tree are right, and that it is balanced.
int checkBalance(const ours::TreeNodeBase *node)
{
    if (node == nullptr) return 0;
    int left = checkBalance(node->left), right = checkBalance(node->right);
    CHECK(left - right <= 1 && right - left <= 1);
    CHECK(node->height == 1 + (left > right ? left : right));
    CHECK(node->left == nullptr || node->left->parent == node);
    CHECK(node->right == nullptr || node->right->parent == node);
    return node->height;
}

template<typename Ours, typename Real>
bool sameElements(const Ours &a, const Real &b)
{
    if (a.size() != b.size()) return false;
    typename Ours::const_iterator it = a.begin();
    for (const auto &element : b) {
        if (!(*it == element)) return false;
        ++it;
    }
    if (it != a.end()) return false;
    for (auto real = b.rbegin(); real != b.rend(); ++real)
        if (!(*--it == *real)) return false;
    return it == a.begin();
}

bool wasAdded(const ours::pair<ours::TreeIterator<Tracked, true>, bool> &result) { return result.second; }
bool wasAdded(const std::pair<std::set<Tracked>::iterator, bool> &result) { return result.second; }
template<typename Iterator> bool wasAdded(Iterator) { return true; }

template<typename Ours, typename Real>
void testSet()
{
    typedef typename Ours::allocator_type Alloc;
    {
        Ours a((Alloc(1))), other((Alloc(2)));
        Real b, realOther;
        for (int step = 0; step < 12000; ++step) {
            int x = randomInt(step % 2000 < 1000 ? 60 : 1000), y = x + randomInt(5);
            switch (randomInt(12)) {
            case 0: case 1: case 2: CHECK(wasAdded(a.insert(Tracked(x))) == wasAdded(b.insert(Tracked(x)))); break;
            case 3: { Tracked t(x); CHECK(wasAdded(a.insert(t)) == wasAdded(b.insert(t))); break; }
            case 4: CHECK(wasAdded(a.emplace(x)) == wasAdded(b.emplace(x))); break;
            case 5: {   // With good and bad hints.
                int hint = randomInt(3) == 0 ? randomInt(1000) : x;
                CHECK(a.insert(a.lower_bound(hint), Tracked(x))->value == x); b.insert(Tracked(x));
                CHECK(a.emplace_hint(a.upper_bound(hint), x)->value == x); b.insert(Tracked(x));
                break;
            }
            case 6: CHECK(a.erase(Tracked(x)) == b.erase(Tracked(x))); break;
            case 7:
                if (!b.empty() && b.lower_bound(x) != b.end()) {
                    a.erase(a.lower_bound(x)); b.erase(b.lower_bound(x));
                }
                break;
            case 8: a.erase(a.lower_bound(x), a.lower_bound(y)); b.erase(b.lower_bound(x), b.lower_bound(y)); break;
            case 9: if (randomInt(10) == 0) { other = a; realOther = b; } break;
            case 10:
                if (randomInt(10) == 0) {
                    Ours third(a, Alloc(3)), moved(ours::move(third));
                    CHECK(sameElements(moved, b) && third.empty());
                    other = ours::move(moved); realOther = b;
                    CHECK(moved.empty());
                    Ours fourth(ours::move(other), Alloc(4));
                    CHECK(sameElements(fourth, b) && other.empty());
                    other = fourth;
                }
                break;
            case 11:
                if (Ours::allocator_type::propagate_on_container_swap::value) { a.swap(other); b.swap(realOther); }
                break;
            }
            CHECK(a.count(x) == b.count(x) && (a.find(x) == a.end()) == (b.find(x) == b.end()));
            CHECK((a.upper_bound(x) == a.end()) == (b.upper_bound(x) == b.end()));
            CHECK(ours::distance(a.equal_range(x).first, a.equal_range(x).second) == long(b.count(x)));
            if (step % 20 == 0) {
                CHECK(sameElements(a, b) && sameElements(other, realOther));
                if (!a.empty()) checkBalance(a.end().node()->left);
                CHECK((a < other) == (b < realOther) && (a == other) == (b == realOther));
            }
        }
    }
    CHECK(Tracked::alive == 0 && AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0);
}

void testExceptions()
{
    for (int operation = 0; operation < 4; ++operation) {
        for (int moment = 0; moment < 100; ++moment) {
            bool hasThrown = false;
            {
                ours::set<Tracked> a;
                for (int i = 0; i < 20; ++i) a.emplace(i);
                Tracked::copiesUntilThrow = moment;
                try {
                    if (operation == 0) ours::set<Tracked> copy(a);
                    if (operation == 1) { ours::set<Tracked> copy; copy = a; }
                    if (operation == 2) for (int i = 0; i < 40; ++i) a.insert(Tracked(i));
                    if (operation == 3) ours::set<Tracked> copy(a.begin(), a.end());
                } catch (int) { hasThrown = true; }
                Tracked::copiesUntilThrow = -1;
                CHECK(Tracked::alive == int(a.size()));
                checkBalance(a.end().node()->left);
            }
            CHECK(Tracked::alive == 0);
            if (!hasThrown) break;
        }
    }

    struct ThrowsSometimes {
        int *calls;
        bool operator()(int a, int b) const { if (--*calls == 0) throw 1; return a < b; }
    };
    int calls = -1;
    ours::set<int, ThrowsSometimes> s(ThrowsSometimes{&calls});
    for (int i = 0; i < 10; ++i) s.insert(i);
    calls = 2;
    CHECK_THROWS(int, s.emplace(20));   // With memory checking on, this shows if it leaks.
    CHECK(s.size() == 10);
}

void testMap()
{
    ours::map<ours::string, int> m = {{"b", 2}, {"a", 1}, {"b", 99}};
    CHECK(m.size() == 2 && m["b"] == 2 && m["new"] == 0 && m.size() == 3);
    m["c"] = 3;
    ours::string key = "d";
    m[ours::move(key)] += 4;
    CHECK(m.at("d") == 4 && m.count("zzz") == 0);
    CHECK_THROWS(ours::out_of_range, m.at("zzz"));
    CHECK(m.insert(ours::make_pair("a", 5)).second == false && m.at("a") == 1);
    CHECK(m.insert(ours::make_pair("e", 5)).first->second == 5);
    CHECK(m.emplace("f", 6).second && m.begin()->first == "a" && (--m.end())->first == "new");
    for (ours::pair<const ours::string, int> &p : m) p.second *= 2;
    CHECK(m["f"] == 12 && m.erase("f") == 1 && m.erase("f") == 0);
    CHECK(m.value_comp()(*m.begin(), *++m.begin()) && m.key_comp()("a", "b"));
    ours::map<ours::string, int> copy = m, moved = ours::move(copy);
    CHECK(moved == m && copy.empty());
    copy = {{"x", 1}};
    CHECK(copy != m && copy.size() == 1);
    swap(copy, m);
    CHECK(m.size() == 1 && copy == moved);

    ours::map<int, MoveOnly> onlyMoves;
    onlyMoves[3] = MoveOnly(7);
    onlyMoves.emplace(4, MoveOnly(8));
    onlyMoves.insert(ours::make_pair(5, MoveOnly(9)));
    CHECK(onlyMoves.at(3).value == 7 && onlyMoves[4].value == 8 && onlyMoves[5].value == 9);

    ours::map<int, int, ours::greater<int>> down = {{1, 1}, {3, 3}, {2, 2}};
    CHECK(down.begin()->first == 3 && down.lower_bound(2)->first == 2);

    // Equal keys must stay in the order in which they were added.
    ours::multimap<int, int> multi;
    std::multimap<int, int> real;
    for (int i = 0; i < 1000; ++i) {
        int k = randomInt(20);
        multi.insert(ours::make_pair(k, i));
        real.insert(std::make_pair(k, i));
    }
    auto it = multi.begin();
    for (auto &p : real) { CHECK(it->first == p.first && it->second == p.second); ++it; }

    // This is how you keep a list of who owns what.
    ours::shared_ptr<int> owner(new int(1));
    ours::set<ours::weak_ptr<int>, ours::owner_less<ours::weak_ptr<int>>> owners;
    owners.insert(owner);
    owners.insert(ours::weak_ptr<int>(owner));
    CHECK(owners.size() == 1);
}

int main()
{
    testSet<ours::set<Tracked, ours::less<Tracked>, NumberedAllocator<Tracked, false>>, std::set<Tracked>>();
    testSet<ours::set<Tracked, ours::less<Tracked>, NumberedAllocator<Tracked, true>>, std::set<Tracked>>();
    testSet<ours::multiset<Tracked, ours::less<Tracked>, NumberedAllocator<Tracked, false>>, std::multiset<Tracked>>();
    testSet<ours::multiset<Tracked, ours::less<Tracked>, NumberedAllocator<Tracked, true>>, std::multiset<Tracked>>();
    testExceptions();
    testMap();
    CHECK(Tracked::alive == 0);
    return finish("set and map");
}
