#ifndef SPECTATOR_TESTS_CHECK
#define SPECTATOR_TESTS_CHECK

#include <cstdio>

// A tiny test framework. Write CHECK(something that should be true), and end
// main() with "return finish(...)". If a check fails, it says where.
//
// This has to be a macro, because a function could not show you the text of the
// condition, or the line that it is on.
#define CHECK(...) checkResult((__VA_ARGS__), #__VA_ARGS__, __FILE__, __LINE__)

// Checks that running this code throws this type of exception.
#define CHECK_THROWS(TYPE, ...)                                  \
    do {                                                         \
        bool hasThrown = false;                                  \
        try { __VA_ARGS__; } catch (const TYPE &) { hasThrown = true; } \
        checkResult(hasThrown, #__VA_ARGS__ " throws " #TYPE, __FILE__, __LINE__); \
    } while (false)

static int checksDone = 0;
static int checksFailed = 0;

inline void checkResult(bool result, const char *text, const char *file, int line)
{
    ++checksDone;
    if (result) return;
    ++checksFailed;
    if (checksFailed <= 20) ::printf("%s:%d: FAILED: %s\n", file, line, text);
}

inline int finish(const char *name)
{
    ::printf("%s: %d checks, %d failed\n", name, checksDone, checksFailed);
    return checksFailed == 0 ? 0 : 1;
}

#endif
