#ifndef SPECTATOR_INVOKE
#define SPECTATOR_INVOKE

#include "../type_traits/logic.h"
#include "../type_traits/primary_types.h"
#include "../type_traits/reference_modifiers.h"
#include "../type_traits/type_relationships.h"
#include "../utility/move_forward.h"

// One way to call everything that can be called.
//
// Functions and lambdas are called like f(a, b). But a pointer to a member
// function needs (object.*f)(b), and if you have a pointer to the object then
// it is ((*pointer).*f)(b). invokeCallable() accepts all of those, and picks
// the right one: overloads whose return type does not compile are ignored.
//
// function, bind, mem_fn, reference_wrapper and result_of are all built on it.

namespace spectator {

// Functions, function pointers, lambdas and objects with an operator().
template<typename Function, typename... Args>
auto invokeCallable(Function &&function, Args &&... args)
-> decltype(spectator::forward<Function>(function)(spectator::forward<Args>(args)...))
{ return spectator::forward<Function>(function)(spectator::forward<Args>(args)...); }

// A member function, called on an object.
template<typename Member, typename Class, typename Object, typename... Args>
auto invokeCallable(Member Class::*function, Object &&object, Args &&... args)
-> decltype((spectator::forward<Object>(object).*function)(spectator::forward<Args>(args)...))
{ return (spectator::forward<Object>(object).*function)(spectator::forward<Args>(args)...); }

// A member function, called on a pointer (or smart pointer) to an object.
template<typename Member, typename Class, typename Pointer, typename... Args>
auto invokeCallable(Member Class::*function, Pointer &&pointer, Args &&... args)
-> decltype(((*spectator::forward<Pointer>(pointer)).*function)(spectator::forward<Args>(args)...))
{ return ((*spectator::forward<Pointer>(pointer)).*function)(spectator::forward<Args>(args)...); }

// A member variable of an object. "Calling" it just reads the variable. The
// enable_if keeps member functions out, because those are handled above.
template<typename Member, typename Class, typename Object,
         typename = typename enable_if<!is_function<Member>::value>::type>
auto invokeCallable(Member Class::*variable, Object &&object)
-> decltype((spectator::forward<Object>(object).*variable))
{ return spectator::forward<Object>(object).*variable; }

// A member variable, reached through a pointer.
template<typename Member, typename Class, typename Pointer,
         typename = typename enable_if<!is_function<Member>::value>::type>
auto invokeCallable(Member Class::*variable, Pointer &&pointer)
-> decltype(((*spectator::forward<Pointer>(pointer)).*variable))
{ return (*spectator::forward<Pointer>(pointer)).*variable; }

// result_of<F(A, B)>::type is what you get back from calling an F with an A
// and a B. (Writing it as F(A, B) is just a compact way to list the types.)
template<typename>
struct result_of;

template<typename Function, typename... Args>
struct result_of<Function(Args...)> {
    typedef decltype(invokeCallable(declval<Function>(), declval<Args>()...)) type;
};

// Can we call a Function with these Args, and use the answer as a Result?
struct IsCallableHelper {
    template<typename Result, typename Function, typename... Args,
             typename Actual = decltype(invokeCallable(declval<Function>(), declval<Args>()...))>
    static integral_constant<bool, is_void<Result>::value || is_convertible<Actual, Result>::value>
    test(int);

    template<typename Result, typename Function, typename... Args>
    static false_type test(...);
};

template<typename Result, typename Function, typename... Args>
struct IsCallable : public decltype(IsCallableHelper::test<Result, Function, Args...>(0)) { };

} // close namespace spectator

#endif
