#ifndef SPECTATOR_NUMBER_CONVERSIONS
#define SPECTATOR_NUMBER_CONVERSIONS

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include "../../limits"
#include "../throw_errors.h"
#include "basic_string.h"

// Turning text into numbers, and numbers into text.
//
// The C library does the real work. We add the checking for errors.

namespace spectator {

// Calls "convert", which is one of the C functions, and checks the result.
//
// Puts the index of the first character after the number in "position".
template<typename Number, typename String, typename Convert>
Number textToNumber(const String &text, size_t *position, Convert convert)
{
    typedef typename String::value_type Char;
    const Char *start = text.c_str();
    Char *stop = nullptr;

    // C functions report problems in a global variable called errno.
    errno = 0;
    Number result = convert(start, &stop);

    if (stop == start) throwInvalidArgument("this text does not start with a number");
    if (errno == ERANGE) throwOutOfRange("this number does not fit");
    if (position != nullptr) *position = stop - start;
    return result;
}

// ---- From string ----
//
// Base 16 is hexadecimal. With base 0, it depends on how the text starts: 0x means
// hexadecimal, and 0 means octal.

inline long stol(const string &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<long>(text, position, [base](const char *start, char **stop) {
        return ::strtol(start, stop, base);
    });
}

inline unsigned long stoul(const string &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<unsigned long>(text, position, [base](const char *start, char **stop) {
        return ::strtoul(start, stop, base);
    });
}

inline long long stoll(const string &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<long long>(text, position, [base](const char *start, char **stop) {
        return ::strtoll(start, stop, base);
    });
}

inline unsigned long long stoull(const string &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<unsigned long long>(text, position, [base](const char *start, char **stop) {
        return ::strtoull(start, stop, base);
    });
}

// There is no C function for int. So get a long, and see if it fits.
inline int stoi(const string &text, size_t *position = nullptr, int base = 10)
{
    long result = spectator::stol(text, position, base);
    if (result < numeric_limits<int>::min() || result > numeric_limits<int>::max())
        throwOutOfRange("this number does not fit");
    return static_cast<int>(result);
}

inline float stof(const string &text, size_t *position = nullptr)
{ return textToNumber<float>(text, position, ::strtof); }

inline double stod(const string &text, size_t *position = nullptr)
{ return textToNumber<double>(text, position, ::strtod); }

inline long double stold(const string &text, size_t *position = nullptr)
{ return textToNumber<long double>(text, position, ::strtold); }

// ---- From wstring ----

inline long stol(const wstring &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<long>(text, position, [base](const wchar_t *start, wchar_t **stop) {
        return ::wcstol(start, stop, base);
    });
}

inline unsigned long stoul(const wstring &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<unsigned long>(text, position, [base](const wchar_t *start, wchar_t **stop) {
        return ::wcstoul(start, stop, base);
    });
}

inline long long stoll(const wstring &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<long long>(text, position, [base](const wchar_t *start, wchar_t **stop) {
        return ::wcstoll(start, stop, base);
    });
}

inline unsigned long long stoull(const wstring &text, size_t *position = nullptr, int base = 10)
{
    return textToNumber<unsigned long long>(text, position,
        [base](const wchar_t *start, wchar_t **stop) {
            return ::wcstoull(start, stop, base);
        });
}

inline int stoi(const wstring &text, size_t *position = nullptr, int base = 10)
{
    long result = spectator::stol(text, position, base);
    if (result < numeric_limits<int>::min() || result > numeric_limits<int>::max())
        throwOutOfRange("this number does not fit");
    return static_cast<int>(result);
}

inline float stof(const wstring &text, size_t *position = nullptr)
{ return textToNumber<float>(text, position, ::wcstof); }

inline double stod(const wstring &text, size_t *position = nullptr)
{ return textToNumber<double>(text, position, ::wcstod); }

inline long double stold(const wstring &text, size_t *position = nullptr)
{ return textToNumber<long double>(text, position, ::wcstold); }

// ---- To string ----

template<typename Number>
string numberToText(const char *format, Number number)
{
    // Without space to write to, snprintf only tells us how much it needs.
    const int length = ::snprintf(nullptr, 0, format, number);
    string result(length, ' ');
    ::snprintf(&result[0], length + 1, format, number);
    return result;
}

inline string to_string(int number) { return numberToText("%d", number); }
inline string to_string(long number) { return numberToText("%ld", number); }
inline string to_string(long long number) { return numberToText("%lld", number); }
inline string to_string(unsigned number) { return numberToText("%u", number); }
inline string to_string(unsigned long number) { return numberToText("%lu", number); }
inline string to_string(unsigned long long number) { return numberToText("%llu", number); }
inline string to_string(float number) { return numberToText("%f", number); }
inline string to_string(double number) { return numberToText("%f", number); }
inline string to_string(long double number) { return numberToText("%Lf", number); }

// For the same types as to_string. Digits are the same in a wstring.
template<typename Number>
wstring to_wstring(Number number)
{
    const string text = spectator::to_string(number);
    return wstring(text.begin(), text.end());
}

} // close namespace spectator

#endif
