#ifndef SPECTATOR_COMPARISONS
#define SPECTATOR_COMPARISONS

namespace spectator {

// Function objects: classes with an operator(), so that their objects can be
// called like functions. Containers and algorithms take these to decide how
// to compare things. For example, set<int, greater<int>> sorts downwards.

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

// Our own helpers, which work on any two types without having to name them.
//
// Most algorithms come in two versions: one that uses < or ==, and one where
// you pass your own comparison. We only write out the second one. The first
// one then just calls it with one of these.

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
