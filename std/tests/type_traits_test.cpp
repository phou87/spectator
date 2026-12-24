// Asks our <type_traits> and the real one the same questions about many types,
// and checks that the answers are the same.

#include <spectator/type_traits>
#include <functional>
#include <string>
#include <type_traits>
#include "check.h"

namespace ours = spectator;

struct Empty { };
struct WithData { int data; };
struct FinalAndEmpty final { };
struct Abstract { virtual void f() = 0; };
struct WithVirtual { virtual void f() { } virtual ~WithVirtual() { } };
struct Derived : public WithVirtual { };
struct PrivatelyDerived : private WithData { };
struct NoCopy { NoCopy(const NoCopy &) = delete; NoCopy &operator=(const NoCopy &) = delete; };
struct NoDestructor { ~NoDestructor() = delete; };
struct ThrowingDestructor { ~ThrowingDestructor() noexcept(false) { } };
struct ConvertsToInt { operator int() const { return 0; } };
struct MadeFromInt { MadeFromInt(int) { } };
struct ExplicitFromInt { explicit ExplicitFromInt(int) { } };
union Union { int i; float f; };
enum Enum { ONE };
enum class EnumClass : unsigned char { ONE };

#define SAME(TRAIT, ...) CHECK(ours::TRAIT<__VA_ARGS__>::value == std::TRAIT<__VA_ARGS__>::value)
#define SAME_TYPE(TRAIT, ...) \
    CHECK(std::is_same<typename ours::TRAIT<__VA_ARGS__>::type, typename std::TRAIT<__VA_ARGS__>::type>::value)

// Works for every type, even void.
template<typename T>
void testAnyType()
{
    SAME(is_void, T); SAME(is_integral, T); SAME(is_floating_point, T); SAME(is_array, T);
    SAME(is_pointer, T); SAME(is_lvalue_reference, T); SAME(is_rvalue_reference, T);
    SAME(is_member_object_pointer, T); SAME(is_member_function_pointer, T);
    SAME(is_enum, T); SAME(is_union, T); SAME(is_class, T); SAME(is_function, T);

    SAME(is_reference, T); SAME(is_arithmetic, T); SAME(is_fundamental, T); SAME(is_object, T);
    SAME(is_scalar, T); SAME(is_compound, T); SAME(is_member_pointer, T);

    SAME(is_const, T); SAME(is_volatile, T); SAME(is_trivial, T); SAME(is_trivially_copyable, T);
    SAME(is_standard_layout, T); SAME(is_pod, T); SAME(is_literal_type, T); SAME(is_empty, T);
    SAME(is_polymorphic, T); SAME(is_abstract, T); SAME(is_signed, T); SAME(is_unsigned, T);
    SAME(has_virtual_destructor, T);

    SAME(is_default_constructible, T); SAME(is_trivially_default_constructible, T);
    SAME(is_nothrow_default_constructible, T);
    SAME(is_copy_constructible, T); SAME(is_trivially_copy_constructible, T);
    SAME(is_nothrow_copy_constructible, T);
    SAME(is_move_constructible, T); SAME(is_trivially_move_constructible, T);
    SAME(is_nothrow_move_constructible, T);
    SAME(is_copy_assignable, T); SAME(is_trivially_copy_assignable, T);
    SAME(is_nothrow_copy_assignable, T);
    SAME(is_move_assignable, T); SAME(is_trivially_move_assignable, T);
    SAME(is_nothrow_move_assignable, T);
    SAME(is_destructible, T); SAME(is_trivially_destructible, T); SAME(is_nothrow_destructible, T);

    SAME(rank, T); SAME(extent, T); SAME(extent, T, 1);

    SAME_TYPE(remove_const, T); SAME_TYPE(remove_volatile, T); SAME_TYPE(remove_cv, T);
    SAME_TYPE(add_const, T); SAME_TYPE(add_volatile, T); SAME_TYPE(add_cv, T);
    SAME_TYPE(remove_reference, T); SAME_TYPE(add_lvalue_reference, T);
    SAME_TYPE(add_rvalue_reference, T);
    SAME_TYPE(remove_pointer, T); SAME_TYPE(remove_extent, T); SAME_TYPE(remove_all_extents, T);
    SAME_TYPE(decay, T);
}

template<typename T>
void testWithCv()
{
    testAnyType<T>();
    testAnyType<const T>();
    testAnyType<volatile T>();
    testAnyType<const volatile T>();
    SAME_TYPE(add_pointer, T); SAME_TYPE(add_pointer, const T);
}

template<typename From, typename To>
void testPair()
{
    SAME(is_same, From, To); SAME(is_convertible, From, To);
    SAME(is_constructible, From, To); SAME(is_nothrow_constructible, From, To);
    SAME(is_trivially_constructible, From, To);
    SAME(is_assignable, From, To); SAME(is_nothrow_assignable, From, To);
    SAME(is_trivially_assignable, From, To);
}

// Tries every combination of the given types.
template<typename From, typename... Tos>
void testPairsFrom()
{
    int expand[] = { (testPair<From, Tos>(), 0)... };
    (void)expand;
}

template<typename... Types>
void testAllPairs()
{
    int expand[] = { (testPairsFrom<Types, Types...>(), 0)... };
    (void)expand;
}

template<typename T>
void testSignChange()
{
    SAME_TYPE(make_signed, T); SAME_TYPE(make_signed, const T);
    SAME_TYPE(make_unsigned, T); SAME_TYPE(make_unsigned, const volatile T);
}

struct Callable {
    int operator()(int) { return 0; }
    double operator()(const char *) const { return 0; }
    int member;
    long method(int) const { return 0; }
};

int main()
{
    testWithCv<void>(); testWithCv<std::nullptr_t>();
    testWithCv<bool>(); testWithCv<char>(); testWithCv<signed char>(); testWithCv<unsigned char>();
    testWithCv<wchar_t>(); testWithCv<char16_t>(); testWithCv<char32_t>();
    testWithCv<short>(); testWithCv<unsigned short>(); testWithCv<int>(); testWithCv<unsigned>();
    testWithCv<long>(); testWithCv<unsigned long>();
    testWithCv<long long>(); testWithCv<unsigned long long>();
    testWithCv<float>(); testWithCv<double>(); testWithCv<long double>();
    testWithCv<int *>(); testWithCv<const int *>(); testWithCv<void *>(); testWithCv<void (*)()>();
    testWithCv<int[3]>(); testWithCv<int[3][4]>(); testWithCv<int[]>(); testWithCv<int[][4]>();
    testWithCv<Empty>(); testWithCv<WithData>(); testWithCv<FinalAndEmpty>();
    testWithCv<Abstract>(); testWithCv<WithVirtual>(); testWithCv<Derived>();
    testWithCv<PrivatelyDerived>(); testWithCv<NoCopy>(); testWithCv<NoDestructor>();
    testWithCv<ThrowingDestructor>(); testWithCv<ConvertsToInt>(); testWithCv<std::string>();
    testWithCv<Union>(); testWithCv<Enum>(); testWithCv<EnumClass>();
    testWithCv<int WithData::*>(); testWithCv<void (WithData::*)()>();
    testWithCv<void (WithData::*)() const>();
    testAnyType<int &>(); testAnyType<int &&>(); testAnyType<const int &>();
    testAnyType<Abstract &>(); testAnyType<int (&)[3]>(); testAnyType<void (&)()>();
    testAnyType<void()>(); testAnyType<int(int, ...)>(); testAnyType<void() const>();
    testAnyType<void() &&>();

    testAllPairs<void, const void, int, const int, int &, const int &, int &&, long, double, bool,
                 int *, const int *, void *, std::nullptr_t, int[3], int (&)[3], void(), void (*)(),
                 Empty, WithData, WithData &, Derived, Derived *, WithVirtual, WithVirtual *,
                 WithVirtual &, Derived &, PrivatelyDerived *, WithData *, NoCopy, ConvertsToInt,
                 MadeFromInt, ExplicitFromInt, Enum, EnumClass, std::string, const char *>();

    SAME(is_base_of, WithVirtual, Derived); SAME(is_base_of, Derived, WithVirtual);
    SAME(is_base_of, WithData, PrivatelyDerived); SAME(is_base_of, Empty, Empty);
    SAME(is_base_of, int, int);

    testSignChange<char>(); testSignChange<signed char>(); testSignChange<unsigned char>();
    testSignChange<short>(); testSignChange<unsigned short>(); testSignChange<int>();
    testSignChange<unsigned>(); testSignChange<long>(); testSignChange<unsigned long>();
    testSignChange<long long>(); testSignChange<unsigned long long>();
    testSignChange<wchar_t>(); testSignChange<char16_t>(); testSignChange<char32_t>();
    testSignChange<Enum>(); testSignChange<EnumClass>();

    SAME_TYPE(common_type, int, long); SAME_TYPE(common_type, int, double, char);
    SAME_TYPE(common_type, Derived *, WithVirtual *); SAME_TYPE(common_type, const int &, int);
    SAME_TYPE(conditional, true, int, char); SAME_TYPE(conditional, false, int, char);
    SAME_TYPE(enable_if, true, int); SAME_TYPE(underlying_type, EnumClass);

    SAME_TYPE(result_of, Callable &(int)); SAME_TYPE(result_of, const Callable &(const char *));
    SAME_TYPE(result_of, int Callable::*(Callable &)); SAME_TYPE(result_of, int Callable::*(Callable *));
    SAME_TYPE(result_of, int Callable::*(const Callable &)); SAME_TYPE(result_of, int Callable::*(Callable));
    SAME_TYPE(result_of, long (Callable::*(Callable *, int))(int) const);
    SAME_TYPE(result_of, int (*(int))(int));

    CHECK(ours::alignment_of<double>::value == alignof(double));
    CHECK(sizeof(ours::aligned_storage<20, 8>::type) >= 20);
    CHECK(alignof(ours::aligned_storage<20, 8>::type) == 8);
    CHECK(alignof(ours::aligned_storage<1>::type) >= alignof(long double));
    CHECK(sizeof(ours::aligned_union<1, char[9], double>::type) >= 9);
    CHECK(alignof(ours::aligned_union<1, char[9], double>::type) == alignof(double));

    const bool &reference = ours::true_type::value;   // Needs a real variable to refer to.
    CHECK(reference);

    return finish("type_traits");
}
