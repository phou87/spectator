#ifndef SPECTATOR_CHAR_TRAITS
#define SPECTATOR_CHAR_TRAITS

#include "../basic_types.h"

namespace spectator {

// The basic operations on characters, and on arrays of characters.
//
// You can give basic_string a different class like this one, for example to
// make strings that treat "A" and "a" as equal.

// For each type of character, an integer type that can hold every character
// plus one extra value, eof(), that means "there are no more characters".
template<typename Char> struct IntegerForChar { typedef long long type; };
template<> struct IntegerForChar<char>        { typedef int type; };
template<> struct IntegerForChar<char16_t>    { typedef unsigned int type; };
template<> struct IntegerForChar<char32_t>    { typedef unsigned int type; };

template<typename Char>
struct char_traits {
    typedef Char char_type;
    typedef typename IntegerForChar<Char>::type int_type;

    // ---- One character ----

    static void assign(Char &to, const Char &from) noexcept { to = from; }
    static constexpr bool eq(Char a, Char b) noexcept { return a == b; }
    static constexpr bool lt(Char a, Char b) noexcept { return a < b; }

    // ---- An array of characters ----

    // The length of a C-style string, which ends with a character that is 0.
    static size_t length(const Char *text)
    {
        size_t count = 0;
        while (!eq(text[count], Char())) ++count;
        return count;
    }

    // Returns less than 0 if a comes first, more than 0 if b comes first, and
    // 0 if they are equal.
    static int compare(const Char *a, const Char *b, size_t count)
    {
        for (size_t i = 0; i < count; ++i) {
            if (lt(a[i], b[i])) return -1;
            if (lt(b[i], a[i])) return 1;
        }
        return 0;
    }

    static const Char *find(const Char *text, size_t count, const Char &wanted)
    {
        for (size_t i = 0; i < count; ++i)
            if (eq(text[i], wanted))
                return text + i;
        return nullptr;
    }

    static Char *copy(Char *to, const Char *from, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            to[i] = from[i];
        return to;
    }

    // Like copy, but the two may overlap. If we are moving to a place further
    // along, then we have to start at the end. Otherwise, we would overwrite
    // characters before we have copied them.
    static Char *move(Char *to, const Char *from, size_t count)
    {
        if (to < from) {
            for (size_t i = 0; i < count; ++i)
                to[i] = from[i];
        } else {
            for (size_t i = count; i > 0; --i)
                to[i - 1] = from[i - 1];
        }
        return to;
    }

    static Char *assign(Char *to, size_t count, Char value)
    {
        for (size_t i = 0; i < count; ++i)
            to[i] = value;
        return to;
    }

    // ---- Converting to and from int_type ----

    static constexpr int_type eof() noexcept { return static_cast<int_type>(-1); }
    static constexpr int_type not_eof(int_type c) noexcept { return c == eof() ? 0 : c; }
    static constexpr Char to_char_type(int_type c) noexcept { return static_cast<Char>(c); }
    static constexpr int_type to_int_type(Char c) noexcept { return static_cast<int_type>(c); }
    static constexpr bool eq_int_type(int_type a, int_type b) noexcept { return a == b; }
};

// A char can be negative on some computers, but the standard wants it to be
// treated as a number from 0 to 255 in these two.

template<>
constexpr int char_traits<char>::to_int_type(char c) noexcept
{ return static_cast<unsigned char>(c); }

template<>
constexpr bool char_traits<char>::lt(char a, char b) noexcept
{ return static_cast<unsigned char>(a) < static_cast<unsigned char>(b); }

} // close namespace spectator

#endif
