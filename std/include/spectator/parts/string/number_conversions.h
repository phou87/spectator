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
// The C library already has functions for this, such as strtol. They are
// awkward to use, because you have to check for errors in several places. The
// functions here take care of that, and throw an exception if it goes wrong.

namespace spectator {

// Calls "convert", which is one of those C functions, and checks the result.
//
// If "position" is not null, it is set to the index of the first character
// that was not a part of the number.
template<typename Number, typename String, typename Convert>
Number textToNumber(const String &text, size_t *position, Convert convert)
{
    typedef typename String::value_type Char;
    const Char *start = text.c_str();
    Char *stop = nullptr;

    // C functions report problems in a global variable called errno. We put it
    // back afterwards, in case someone still wanted to know what was in there.
    const int oldErrno = errno;
    errno = 0;
    Number result = convert(start, &stop);
    const bool isTooBig = errno == ERANGE;
    errno = oldErrno;

    if (stop == start) throwInvalidArgument("this text does not start with a number");
    if (isTooBig) throwOutOfRange("this number does not fit");
    if (position != nullptr) *position = stop - start;
    return result;
}

// ---- From string ----
//
// The base is 10 for normal numbers, and 16 for hexadecimal ones. With 0, it
// depends on how the text starts: 0x means hexadecimal, and 0 means octal.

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

// Whole numbers. We get the digits from right to left: the last digit is the
// remainder after dividing by 10. Then divide by 10, and repeat.
template<typename String>
String digitsToText(unsigned long long number, bool isNegative)
{
    typedef typename String::value_type Char;
    Char digits[32];   // Enough for a number of 64 bits, which has 20 digits.
    Char *end = digits + 32;
    Char *start = end;

    do {
        *--start = static_cast<Char>('0' + number % 10);
        number /= 10;
    } while (number > 0);

    if (isNegative) *--start = static_cast<Char>('-');
    return String(start, end - start);
}

// The negative of the smallest number does not fit in a long long. But it does
// if we make the number unsigned first, and then take the negative.
template<typename String>
String signedToText(long long number)
{
    unsigned long long positive = number;
    return digitsToText<String>(number < 0 ? 0 - positive : positive, number < 0);
}

inline string to_string(int number) { return signedToText<string>(number); }
inline string to_string(long number) { return signedToText<string>(number); }
inline string to_string(long long number) { return signedToText<string>(number); }
inline string to_string(unsigned number) { return digitsToText<string>(number, false); }
inline string to_string(unsigned long number) { return digitsToText<string>(number, false); }
inline string to_string(unsigned long long number) { return digitsToText<string>(number, false); }

inline wstring to_wstring(int number) { return signedToText<wstring>(number); }
inline wstring to_wstring(long number) { return signedToText<wstring>(number); }
inline wstring to_wstring(long long number) { return signedToText<wstring>(number); }
inline wstring to_wstring(unsigned number) { return digitsToText<wstring>(number, false); }
inline wstring to_wstring(unsigned long number) { return digitsToText<wstring>(number, false); }
inline wstring to_wstring(unsigned long long number) { return digitsToText<wstring>(number, false); }

// Printing decimals correctly is surprisingly difficult, so we leave that to
// C. Calling snprintf without any space to write to tells us how much it needs.

inline string to_string(long double number)
{
    int length = ::snprintf(nullptr, 0, "%Lf", number);
    string result(length, ' ');
    ::snprintf(&result[0], length + 1, "%Lf", number);
    return result;
}

inline string to_string(double number)
{
    int length = ::snprintf(nullptr, 0, "%f", number);
    string result(length, ' ');
    ::snprintf(&result[0], length + 1, "%f", number);
    return result;
}

inline string to_string(float number)
{ return spectator::to_string(static_cast<double>(number)); }

// The result only has digits, a dot, a minus sign, and perhaps "inf" or "nan".
// Those are the same in a wstring, so we can convert character by character.
inline wstring to_wstring(long double number)
{
    string text = spectator::to_string(number);
    return wstring(text.begin(), text.end());
}

inline wstring to_wstring(double number)
{
    string text = spectator::to_string(number);
    return wstring(text.begin(), text.end());
}

inline wstring to_wstring(float number)
{ return spectator::to_wstring(static_cast<double>(number)); }

} // close namespace spectator

#endif
