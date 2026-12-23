#ifndef SPECTATOR_FUNCTION
#define SPECTATOR_FUNCTION

#include <exception>
#include <typeinfo>
#include "../basic_types.h"
#include "../memory/addressof.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"
#include "invoke.h"

namespace spectator {

// Thrown if you call a function object that has nothing in it.
class bad_function_call : public ::std::exception {
public:
    const char *what() const noexcept override { return "bad_function_call"; }
};

// ---- Is there really something to call? ----
//
// Pointers and other function objects can be empty. Anything else, such as a
// lambda, can always be called.

template<typename Signature>
class function;

template<typename T>
bool isEmptyCallable(const T &) { return false; }

template<typename T>
bool isEmptyCallable(T *pointer) { return pointer == nullptr; }

template<typename Member, typename Class>
bool isEmptyCallable(Member Class::*pointer) { return pointer == nullptr; }

template<typename Signature>
bool isEmptyCallable(const function<Signature> &f) { return !f; }

// ---- function<Result(Args...)>: holds anything that you can call that way ----
//
// This one is remarkable. A function<int(int)> can hold a function pointer, or
// a lambda, or your own class. Those are all different types, but the type of
// the function object does not tell you which one is in there!
//
// The trick is called "type erasure". Inside, there is an abstract class,
// Holder, with virtual functions for all that we need to do. For each type that
// you put in, the compiler makes a class that inherits from it. The function
// object only has a pointer to the abstract class, so it does not have to know.
template<typename Result, typename... Args>
class function<Result(Args...)> {
private:
    class Holder {
    public:
        virtual ~Holder() { }
        virtual Result call(Args... args) = 0;
        virtual Holder *copy() const = 0;
        virtual const ::std::type_info &type() const noexcept = 0;
        virtual void *address() noexcept = 0;
    };

    template<typename Callable>
    class HolderOf : public Holder {
    public:
        explicit HolderOf(Callable callable) : callable_(spectator::move(callable)) { }

        Result call(Args... args) override
        { return callAndConvert(is_void<Result>(), spectator::forward<Args>(args)...); }

        Holder *copy() const override { return new HolderOf(callable_); }

        const ::std::type_info &type() const noexcept override { return typeid(Callable); }

        void *address() noexcept override
        { return const_cast<void *>(static_cast<const void *>(spectator::addressof(callable_))); }

    private:
        Result callAndConvert(false_type, Args... args)
        { return invokeCallable(callable_, spectator::forward<Args>(args)...); }

        // If the result is void, then ignore whatever the callable returns.
        Result callAndConvert(true_type, Args... args)
        { static_cast<void>(invokeCallable(callable_, spectator::forward<Args>(args)...)); }

        Callable callable_;
    };

public:
    typedef Result result_type;

    function() noexcept : holder_(nullptr) { }
    function(nullptr_t) noexcept : holder_(nullptr) { }

    function(const function &other)
        : holder_(other.holder_ == nullptr ? nullptr : other.holder_->copy()) { }

    function(function &&other) noexcept : holder_(other.holder_)
    { other.holder_ = nullptr; }

    // From anything that can be called with these arguments.
    template<typename Callable, typename = typename enable_if<
        IsCallable<Result, Callable &, Args...>::value>::type>
    function(Callable callable) : holder_(nullptr)
    {
        if (!isEmptyCallable(callable))
            holder_ = new HolderOf<Callable>(spectator::move(callable));
    }

    ~function() { delete holder_; }

    // One assignment for everything. The parameter "other" is already a new
    // function object, made by one of the constructors above. So we trade
    // places with it, and it takes our old contents with it when it goes.
    function &operator=(function other) noexcept
    {
        swap(other);
        return *this;
    }

    void swap(function &other) noexcept { spectator::swap(holder_, other.holder_); }

    explicit operator bool() const noexcept { return holder_ != nullptr; }

    Result operator()(Args... args) const
    {
        if (holder_ == nullptr) throw bad_function_call();
        return holder_->call(spectator::forward<Args>(args)...);
    }

    // What is in there? If you guess the type correctly, you get a pointer to
    // it, and otherwise you get null.

    const ::std::type_info &target_type() const noexcept
    { return holder_ == nullptr ? typeid(void) : holder_->type(); }

    template<typename Callable>
    Callable *target() noexcept
    {
        if (target_type() != typeid(Callable)) return nullptr;
        return static_cast<Callable *>(holder_->address());
    }

    template<typename Callable>
    const Callable *target() const noexcept
    {
        if (target_type() != typeid(Callable)) return nullptr;
        return static_cast<const Callable *>(holder_->address());
    }

private:
    Holder *holder_;
};

template<typename Signature>
void swap(function<Signature> &a, function<Signature> &b) noexcept
{ a.swap(b); }

template<typename Signature>
bool operator==(const function<Signature> &f, nullptr_t) noexcept
{ return !f; }

template<typename Signature>
bool operator==(nullptr_t, const function<Signature> &f) noexcept
{ return !f; }

template<typename Signature>
bool operator!=(const function<Signature> &f, nullptr_t) noexcept
{ return static_cast<bool>(f); }

template<typename Signature>
bool operator!=(nullptr_t, const function<Signature> &f) noexcept
{ return static_cast<bool>(f); }

} // close namespace spectator

#endif
