#ifndef SPECTATOR_REFERENCE_WRAPPER
#define SPECTATOR_REFERENCE_WRAPPER

#include "../memory/addressof.h"
#include "../type_traits/reference_modifiers.h"
#include "../utility/move_forward.h"
#include "invoke.h"

namespace spectator {

// An object that stands in for a reference.
//
// Real references are limited. For example, you cannot have a vector of them.
// Also, functions such as make_pair and bind copy what you give them. If you
// pass ref(x) instead of x, they copy this small object, and it still refers to
// the original x.
template<typename T>
class reference_wrapper {
public:
    typedef T type;

    reference_wrapper(T &object) noexcept : pointer_(spectator::addressof(object)) { }

    // A reference to something temporary would soon refer to nothing at all.
    reference_wrapper(T &&) = delete;

    reference_wrapper(const reference_wrapper &) noexcept = default;
    reference_wrapper &operator=(const reference_wrapper &) noexcept = default;

    T &get() const noexcept { return *pointer_; }

    // It turns into a normal reference all by itself.
    operator T &() const noexcept { return *pointer_; }

    // If it refers to a function, you can call it.
    template<typename... Args>
    typename result_of<T &(Args &&...)>::type operator()(Args &&... args) const
    { return invokeCallable(get(), spectator::forward<Args>(args)...); }

private:
    T *pointer_;
};

template<typename T>
reference_wrapper<T> ref(T &object) noexcept
{ return reference_wrapper<T>(object); }

template<typename T>
reference_wrapper<T> ref(reference_wrapper<T> wrapper) noexcept
{ return wrapper; }

template<typename T>
reference_wrapper<const T> cref(const T &object) noexcept
{ return reference_wrapper<const T>(object); }

template<typename T>
reference_wrapper<const T> cref(reference_wrapper<T> wrapper) noexcept
{ return reference_wrapper<const T>(wrapper.get()); }

template<typename T>
void ref(const T &&) = delete;

template<typename T>
void cref(const T &&) = delete;

} // close namespace spectator

#endif
