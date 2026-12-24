#ifndef SPECTATOR_COMPARISONS
#define SPECTATOR_COMPARISONS

namespace spectator {

// Function objects: classes with an operator(), so that you can call their objects
// like functions. For example, set<int, greater<int>> sorts downwards.

template<typename T>
struct equal_to {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a == b; }
};

template<typename T>
struct not_equal_to {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a != b; }
};

template<typename T>
struct less {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a < b; }
};

template<typename T>
struct greater {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a > b; }
};

template<typename T>
struct less_equal {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a <= b; }
};

template<typename T>
struct greater_equal {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a >= b; }
};

// Our own helpers, for any two types. Most algorithms have a version that uses <
// or ==, and a version with your own comparison. The first one calls the second
// one with one of these.

struct LessThan {
    template<typename A, typename B>
    bool operator()(const A &a, const B &b) const { return a < b; }
};

struct EqualTo {
    template<typename A, typename B>
    bool operator()(const A &a, const B &b) const { return a == b; }
};

} // close namespace spectator

#endif
