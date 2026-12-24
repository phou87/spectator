// Tests for string, by doing the same random things to ours and the real one.

#include <spectator/functional>
#include <spectator/string>
#include <limits>
#include <random>
#include <string>
#include "check.h"
#include "test_types.h"

namespace ours = spectator;

std::mt19937 generator(5);
int randomInt(int limit) { return generator() % limit; }

typedef ours::basic_string<char, ours::char_traits<char>, NumberedAllocator<char, false>> Text;
typedef ours::basic_string<char, ours::char_traits<char>, NumberedAllocator<char, true>> MovingText;

std::string randomText(int limit)
{
    std::string result(randomInt(limit), ' ');
    for (char &c : result) c = 'a' + randomInt(3);
    return result;
}

int sign(int x) { return x < 0 ? -1 : x > 0; }

template<typename String>
bool same(const String &a, const std::string &b)
{
    return a.size() == b.size() && std::string(a.c_str(), a.size()) == b &&
           a.c_str()[a.size()] == '\0' && a.capacity() >= a.size();
}

template<typename String>
void testRandomly()
{
    typedef typename String::allocator_type Alloc;
    {
        String a((Alloc(1))), other((Alloc(2)));
        std::string b, realOther;
        for (int step = 0; step < 30000; ++step) {
            int size = b.size();
            int i = randomInt(size + 1), n = randomInt(8), k = randomInt(size + 1);
            std::string text = randomText(step % 2 ? 5 : 30);
            const char *c = text.c_str();
            int ti = randomInt(text.size() + 1), tn = randomInt(6);
            String t(c, Alloc(3));
            CHECK(same(t, text));
            switch (randomInt(28)) {
            case 0: case 1: a += c; b += text; break;
            case 2: a.push_back('x'); b.push_back('x'); break;
            case 3: a.append(t, ti, tn); b.append(text, ti, tn); break;
            case 4: a.append(n, 'n'); b.append(n, 'n'); break;
            case 5: a.append(a); b.append(b); break;
            case 6: a.append(a.c_str() + i, size - i); b.append(std::string(b, i)); break;
            case 7: a.insert(i, c); b.insert(i, c); break;
            case 8: a.insert(i, t, ti, tn); b.insert(i, text, ti, tn); break;
            case 9: a.insert(i, a); b.insert(i, std::string(b)); break;
            case 10: CHECK(a.insert(a.begin() + i, 'q') == a.begin() + i); b.insert(b.begin() + i, 'q'); break;
            case 11: a.insert(a.begin() + i, text.data(), text.data() + text.size()); b.insert(b.begin() + i, text.begin(), text.end()); break;
            case 12: a.erase(i, n); b.erase(i, n); break;
            case 13: a.erase(i); b.erase(i); break;
            case 14: if (i < size) { CHECK(a.erase(a.begin() + i) == a.begin() + i); b.erase(b.begin() + i); } break;
            case 15: a.replace(i, n, c); b.replace(i, n, c); break;
            case 16: a.replace(i, n, t, ti, tn); b.replace(i, n, text, ti, tn); break;
            case 17: a.replace(i, n, a); b.replace(i, n, std::string(b)); break;
            case 18: a.replace(i, n, tn, 'r'); b.replace(i, n, tn, 'r'); break;
            case 19: a.replace(a.begin() + i, a.end(), text.data(), text.data() + text.size()); b.replace(b.begin() + i, b.end(), text.begin(), text.end()); break;
            case 20: a.resize(k); b.resize(k); break;
            case 21: a.resize(size + n, 'z'); b.resize(size + n, 'z'); break;
            case 22: a = t; b = text; break;
            case 23: other = a; realOther = b; break;
            case 24: { String third(a), moved(ours::move(third)); CHECK(same(moved, b) && same(third, "")); other = ours::move(moved); CHECK(same(moved, "")); realOther = b; break; }
            case 25: { String third(a, Alloc(4)), moved(ours::move(third), Alloc(5)); CHECK(same(moved, b)); a = ours::move(moved); break; }
            case 26: a.reserve(randomInt(100)); CHECK(a.capacity() >= b.size()); break;
            case 27: if (Alloc::propagate_on_container_swap::value) { a.swap(other); b.swap(realOther); } else a.shrink_to_fit(); break;
            }
            CHECK(same(a, b) && same(other, realOther));

            size = b.size();
            std::size_t p = randomInt(size + 3), q = step % 3 ? p : std::string::npos;
            std::string shortText = text.substr(0, randomInt(4));
            const char *s = shortText.c_str();
            CHECK(a.find(s, p) == b.find(s, p)); CHECK(a.rfind(s, q) == b.rfind(s, q));
            CHECK(a.find('b', p) == b.find('b', p)); CHECK(a.rfind('b', q) == b.rfind('b', q));
            CHECK(a.find_first_of(s, p) == b.find_first_of(s, p)); CHECK(a.find_last_of(s, q) == b.find_last_of(s, q));
            CHECK(a.find_first_not_of(s, p) == b.find_first_not_of(s, p));
            CHECK(a.find_last_not_of(s, q) == b.find_last_not_of(s, q));
            CHECK(sign(a.compare(c)) == sign(b.compare(c)) && sign(a.compare(other)) == sign(b.compare(realOther)));
            i = randomInt(size + 1);
            CHECK(sign(a.compare(i, n, t, ti = 0, tn)) == sign(b.compare(i, n, text, 0, tn)));
            CHECK((a < c) == (b < c) && (a == c) == (b == c) && (c < a) == (c < b) && (a >= c) == (b >= c));
            CHECK((a < other) == (b < realOther) && (a <= other) == (b <= realOther) && (a != other) == (b != realOther));
            CHECK(same(a.substr(i, n), b.substr(i, n)));
            if (b.size() > 150) { a.clear(); b.clear(); }
        }
    }
    CHECK(AllocatorErrors::blocks == 0 && AllocatorErrors::mistakes == 0);
}

void testSmallThings()
{
    ours::string s = "hello";
    CHECK(s + " " + "world" == "hello world" && 'x' + s == "xhello" && "a" + s + 'b' == "ahellob");
    CHECK(s + s == "hellohello" && s + ours::string("!") == "hello!" && ours::string("1") + ours::string("2") == "12");
    CHECK(s.front() == 'h' && s.back() == 'o' && s[5] == '\0' && s.at(1) == 'e');
    CHECK_THROWS(ours::out_of_range, s.at(5));
    CHECK_THROWS(ours::out_of_range, s.substr(6));
    CHECK_THROWS(std::exception, s.insert(9, "x"));
    CHECK_THROWS(ours::length_error, s.append(s.max_size(), 'x'));
    CHECK(s == "hello" && ours::string(3, 'x') == "xxx" && ours::string({'a', 'b'}) == "ab");
    CHECK(ours::string("a\0b", 3).size() == 3);
    CHECK(ours::string(s, 1, 3) == "ell" && ours::string("\xff") > ours::string("a"));
    char buffer[4] = {};
    CHECK(s.copy(buffer, 3, 1) == 3 && ours::string(buffer) == "ell");
    const ours::string &same = s;
    s = same;
    s.swap(s);
    CHECK(s == "hello");
    const std::size_t &npos = ours::string::npos;   // Needs a real variable to refer to.
    CHECK(npos == std::string::npos);
    CHECK(ours::u16string(u"ab").size() == 2 && ours::u32string(U"abc") == U"abc" && ours::wstring(L"x") + L'y' == L"xy");
    CHECK(ours::hash<ours::string>()("abc") == ours::hash<ours::string>()("abc"));
    CHECK(ours::hash<ours::string>()("abc") != ours::hash<ours::string>()("acb"));
    CHECK(ours::runtime_error("oops").what() == ours::string("oops"));
}

template<typename T>
void testToString()
{
    typedef std::numeric_limits<T> Limits;
    T numbers[] = {0, 1, 9, 10, 12345, T(-1), T(-10), Limits::min(), Limits::max(), T(Limits::max() / 3)};
    for (T x : numbers) {
        CHECK(same(ours::to_string(x), std::to_string(x)));
        CHECK(ours::to_wstring(x) == std::to_wstring(x).c_str());
    }
}

void testNumbers()
{
    testToString<int>(); testToString<unsigned>(); testToString<long>(); testToString<unsigned long>();
    testToString<long long>(); testToString<unsigned long long>();
    testToString<float>(); testToString<double>(); testToString<long double>();

    std::size_t used = 0;
    CHECK(ours::stoi("  42abc", &used) == 42 && used == 4 && ours::stoi("-7") == -7);
    CHECK(ours::stoi("ff", nullptr, 16) == 255 && ours::stoi("0x1f", nullptr, 0) == 31);
    CHECK(ours::stol(L"99") == 99 && ours::stoull("18446744073709551615") == 18446744073709551615ULL);
    CHECK(ours::stoll("-9223372036854775808") == std::numeric_limits<long long>::min());
    CHECK(ours::stoul("12") == 12 && ours::stod("2.5e2") == 250 && ours::stof("0.5") == 0.5f);
    CHECK(ours::stold("1.25") == 1.25L && ours::stod(L"1.5", &used) == 1.5 && used == 3);
    CHECK_THROWS(ours::invalid_argument, ours::stoi("abc"));
    CHECK_THROWS(ours::invalid_argument, ours::stod(""));
    CHECK_THROWS(ours::out_of_range, ours::stoi("2147483648"));
    CHECK_THROWS(ours::out_of_range, ours::stol("99999999999999999999"));
    CHECK_THROWS(ours::out_of_range, ours::stod("1e999"));
}

int main()
{
    testRandomly<Text>();
    testRandomly<MovingText>();
    testSmallThings();
    {
        ours::string s = "abcdef";
        s.replace(s.begin() + 1, s.begin() + 3, {'x', 'y', 'z'});
        CHECK(s == "axyzdef");
        s = "abaaa";
        CHECK(s.find_last_not_of('a') == 1 && s.find_first_not_of('a') == 1);
        CHECK(ours::string("aaa").find_last_not_of('a') == ours::string::npos);
        CHECK(s.find_last_not_of('a', 0) == ours::string::npos);
    }
    testNumbers();
    return finish("string");
}
