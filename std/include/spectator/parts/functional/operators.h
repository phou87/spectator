#ifndef SPECTATOR_OPERATORS
#define SPECTATOR_OPERATORS

namespace spectator {

// Function objects for the other operators. (See comparisons.h for == and <.)
// For example, this multiplies all numbers in v:
//
//     accumulate(v.begin(), v.end(), 1, multiplies<int>())

// ---- Arithmetic ----

template<typename T>
struct plus {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a + b; }
};

template<typename T>
struct minus {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a - b; }
};

template<typename T>
struct multiplies {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a * b; }
};

template<typename T>
struct divides {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a / b; }
};

template<typename T>
struct modulus {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a % b; }
};

template<typename T>
struct negate {
    typedef T argument_type;
    typedef T result_type;
    T operator()(const T &a) const { return -a; }
};

// ---- true and false ----

template<typename T>
struct logical_and {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a && b; }
};

template<typename T>
struct logical_or {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef bool result_type;
    bool operator()(const T &a, const T &b) const { return a || b; }
};

template<typename T>
struct logical_not {
    typedef T argument_type;
    typedef bool result_type;
    bool operator()(const T &a) const { return !a; }
};

// ---- Bits ----

template<typename T>
struct bit_and {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a & b; }
};

template<typename T>
struct bit_or {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a | b; }
};

template<typename T>
struct bit_xor {
    typedef T first_argument_type;
    typedef T second_argument_type;
    typedef T result_type;
    T operator()(const T &a, const T &b) const { return a ^ b; }
};

// ---- Turning a question around ----

// not1(isEven) gives a function that says whether a number is not even. This
// only works on function objects that have an argument_type inside them.
template<typename Predicate>
class unary_negate {
public:
    typedef typename Predicate::argument_type argument_type;
    typedef bool result_type;

    explicit unary_negate(const Predicate &predicate) : predicate_(predicate) { }

    bool operator()(const argument_type &a) const { return !predicate_(a); }

private:
    Predicate predicate_;
};

template<typename Predicate>
unary_negate<Predicate> not1(const Predicate &predicate)
{ return unary_negate<Predicate>(predicate); }

// The same, for a function with two arguments.
template<typename Predicate>
class binary_negate {
public:
    typedef typename Predicate::first_argument_type first_argument_type;
    typedef typename Predicate::second_argument_type second_argument_type;
    typedef bool result_type;

    explicit binary_negate(const Predicate &predicate) : predicate_(predicate) { }

    bool operator()(const first_argument_type &a, const second_argument_type &b) const
    { return !predicate_(a, b); }

private:
    Predicate predicate_;
};

template<typename Predicate>
binary_negate<Predicate> not2(const Predicate &predicate)
{ return binary_negate<Predicate>(predicate); }

} // close namespace spectator

#endif
