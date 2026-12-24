#include <spectator/limits>
#include <limits>
#include "check.h"

#define SAME(NAME) CHECK(Ours::NAME == Real::NAME)
#define SAME_VALUE(NAME) CHECK(Ours::NAME() == Real::NAME())

template<typename T>
void test()
{
    typedef spectator::numeric_limits<T> Ours;
    typedef std::numeric_limits<T> Real;
    SAME(is_specialized); SAME(is_signed); SAME(is_integer); SAME(is_exact); SAME(is_bounded);
    SAME(is_modulo); SAME(is_iec559); SAME(has_infinity); SAME(has_quiet_NaN);
    SAME(has_signaling_NaN); SAME(has_denorm_loss); SAME(tinyness_before); SAME(radix);
    SAME(digits); SAME(digits10); SAME(max_digits10); SAME(min_exponent); SAME(min_exponent10);
    SAME(max_exponent); SAME(max_exponent10);
    CHECK(int(Ours::has_denorm) == int(Real::has_denorm));
    CHECK(int(Ours::round_style) == int(Real::round_style));
    SAME_VALUE(min); SAME_VALUE(max); SAME_VALUE(lowest); SAME_VALUE(epsilon);
    SAME_VALUE(round_error); SAME_VALUE(infinity); SAME_VALUE(denorm_min);
    const int &reference = Ours::digits;   // Needs a real variable to refer to.
    CHECK(reference == Real::digits);
    CHECK((Ours::quiet_NaN() != Ours::quiet_NaN()) == Real::has_quiet_NaN);
}

int main()
{
    test<bool>(); test<char>(); test<signed char>(); test<unsigned char>(); test<wchar_t>();
    test<char16_t>(); test<char32_t>(); test<short>(); test<unsigned short>(); test<int>();
    test<unsigned>(); test<long>(); test<unsigned long>(); test<long long>();
    test<unsigned long long>(); test<float>(); test<double>(); test<long double>();
    test<const int>(); test<const volatile double>(); test<int *>();
    return finish("limits");
}
