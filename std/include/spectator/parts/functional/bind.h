#ifndef SPECTATOR_BIND
#define SPECTATOR_BIND

#include "../../tuple"
#include "../basic_types.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../utility/index_sequence.h"
#include "../utility/move_forward.h"
#include "invoke.h"
#include "reference_wrapper.h"

namespace spectator {

// ---- mem_fn: turns a pointer to a member into a normal function ----
//
//     auto getSize = mem_fn(&string::size);
//     getSize(text);                          // The same as text.size().

template<typename MemberPointer>
class MemberFunction {
public:
    explicit MemberFunction(MemberPointer pointer) : pointer_(pointer) { }

    template<typename... Args>
    typename result_of<MemberPointer(Args &&...)>::type operator()(Args &&... args) const
    { return invokeCallable(pointer_, spectator::forward<Args>(args)...); }

private:
    MemberPointer pointer_;
};

template<typename Member, typename Class>
MemberFunction<Member Class::*> mem_fn(Member Class::*pointer) noexcept
{ return MemberFunction<Member Class::*>(pointer); }

// ---- Placeholders ----

// Stands for "argument number N of the call". The first one is number 1.
template<int N>
struct Placeholder { };

namespace placeholders {

const Placeholder<1> _1 = Placeholder<1>();
const Placeholder<2> _2 = Placeholder<2>();
const Placeholder<3> _3 = Placeholder<3>();
const Placeholder<4> _4 = Placeholder<4>();
const Placeholder<5> _5 = Placeholder<5>();
const Placeholder<6> _6 = Placeholder<6>();
const Placeholder<7> _7 = Placeholder<7>();
const Placeholder<8> _8 = Placeholder<8>();
const Placeholder<9> _9 = Placeholder<9>();

} // close namespace placeholders

template<typename T>
struct is_placeholder : public integral_constant<int, 0> { };

template<int N>
struct is_placeholder<Placeholder<N>> : public integral_constant<int, N> { };

template<typename T>
struct is_placeholder<T const> : public is_placeholder<T> { };

// ---- bind: fills in some arguments of a function in advance ----
//
//     auto half = bind(divide, _1, 2);
//     half(10);                               // The same as divide(10, 2).
//
// These days, a lambda is nearly always easier to read:
//
//     auto half = [](int x) { return divide(x, 2); };

template<typename Function, typename... BoundArgs>
class BoundFunction;

template<typename T>
struct is_bind_expression : public false_type { };

template<typename Function, typename... BoundArgs>
struct is_bind_expression<BoundFunction<Function, BoundArgs...>> : public true_type { };

template<typename T>
struct is_bind_expression<T const> : public is_bind_expression<T> { };

// When you call half(10), we have two sets of arguments: the ones that were
// given to bind, and the ones that are given now. For each of the first set,
// select() decides what the function should really get.

// An ordinary value: pass that.
template<typename Bound, bool IsPlaceholder = is_placeholder<Bound>::value != 0,
         bool IsNestedBind = is_bind_expression<Bound>::value>
struct ArgumentSelector {
    template<typename CallArgs>
    static Bound &select(Bound &bound, CallArgs &) { return bound; }
};

// A reference_wrapper: pass what it refers to.
template<typename T>
struct ArgumentSelector<reference_wrapper<T>, false, false> {
    template<typename CallArgs>
    static T &select(const reference_wrapper<T> &bound, CallArgs &) { return bound.get(); }
};

template<typename T>
struct ArgumentSelector<const reference_wrapper<T>, false, false>
    : public ArgumentSelector<reference_wrapper<T>, false, false> { };

// A placeholder: pass the argument of the call that has this number.
template<typename Bound>
struct ArgumentSelector<Bound, true, false> {
    static constexpr size_t INDEX = is_placeholder<Bound>::value - 1;

    template<typename CallArgs>
    static typename tuple_element<INDEX, CallArgs>::type &&select(Bound &, CallArgs &callArgs)
    {
        typedef typename tuple_element<INDEX, CallArgs>::type Argument;
        return spectator::forward<Argument>(spectator::get<INDEX>(callArgs));
    }
};

// Another bind: call that one first, with the same arguments, and pass on what
// it returns.
template<typename Bound>
struct ArgumentSelector<Bound, false, true> {
    template<typename CallArgs>
    static auto select(Bound &bound, CallArgs &callArgs) -> decltype(bound.callWith(callArgs))
    { return bound.callWith(callArgs); }
};

// Calls the function with the right arguments.
template<typename Function, typename Bound, size_t... Is, typename CallArgs>
auto callBound(Function &function, Bound &bound, IndexSequence<Is...>, CallArgs &callArgs)
-> decltype(invokeCallable(
    function,
    ArgumentSelector<typename remove_reference<decltype(spectator::get<Is>(bound))>::type>
        ::select(spectator::get<Is>(bound), callArgs)...))
{
    (void)callArgs;   // If there are no placeholders, then it is not used.
    return invokeCallable(
        function,
        ArgumentSelector<typename remove_reference<decltype(spectator::get<Is>(bound))>::type>
            ::select(spectator::get<Is>(bound), callArgs)...);
}

template<typename Function, typename... BoundArgs>
class BoundFunction {
private:
    typedef tuple<BoundArgs...> Bound;
    typedef typename MakeIndexSequence<sizeof...(BoundArgs)>::type Indexes;

public:
    template<typename OtherFunction, typename... OtherArgs>
    explicit BoundFunction(piecewise_construct_t, OtherFunction &&function, OtherArgs &&... args)
        : function_(spectator::forward<OtherFunction>(function)),
          bound_(spectator::forward<OtherArgs>(args)...) { }

    template<typename CallArgs>
    auto callWith(CallArgs &callArgs)
    -> decltype(callBound(declval<Function &>(), declval<Bound &>(), Indexes(), callArgs))
    { return callBound(function_, bound_, Indexes(), callArgs); }

    template<typename CallArgs>
    auto callWith(CallArgs &callArgs) const
    -> decltype(callBound(declval<const Function &>(), declval<const Bound &>(),
                          Indexes(), callArgs))
    { return callBound(function_, bound_, Indexes(), callArgs); }

    template<typename... Args>
    auto operator()(Args &&... args)
    -> decltype(callBound(declval<Function &>(), declval<Bound &>(), Indexes(),
                          declval<tuple<Args &&...> &>()))
    {
        tuple<Args &&...> callArgs(spectator::forward<Args>(args)...);
        return callWith(callArgs);
    }

    template<typename... Args>
    auto operator()(Args &&... args) const
    -> decltype(callBound(declval<const Function &>(), declval<const Bound &>(), Indexes(),
                          declval<tuple<Args &&...> &>()))
    {
        tuple<Args &&...> callArgs(spectator::forward<Args>(args)...);
        return callWith(callArgs);
    }

private:
    Function function_;
    Bound bound_;
};

template<typename Function, typename... Args>
BoundFunction<typename decay<Function>::type, typename decay<Args>::type...>
bind(Function &&function, Args &&... args)
{
    return BoundFunction<typename decay<Function>::type, typename decay<Args>::type...>(
        piecewise_construct,
        spectator::forward<Function>(function), spectator::forward<Args>(args)...);
}

// With bind<Result>(...), you choose the type of the result yourself. For that,
// we wrap the function in one that does the conversion.
template<typename Result, typename Function>
class ConvertResult {
public:
    explicit ConvertResult(Function function) : function_(spectator::move(function)) { }

    template<typename... Args>
    Result operator()(Args &&... args)
    { return static_cast<Result>(invokeCallable(function_, spectator::forward<Args>(args)...)); }

    template<typename... Args>
    Result operator()(Args &&... args) const
    { return static_cast<Result>(invokeCallable(function_, spectator::forward<Args>(args)...)); }

private:
    Function function_;
};

template<typename Result, typename Function, typename... Args>
BoundFunction<ConvertResult<Result, typename decay<Function>::type>,
              typename decay<Args>::type...>
bind(Function &&function, Args &&... args)
{
    typedef ConvertResult<Result, typename decay<Function>::type> Converter;
    return BoundFunction<Converter, typename decay<Args>::type...>(
        piecewise_construct,
        Converter(spectator::forward<Function>(function)), spectator::forward<Args>(args)...);
}

} // close namespace spectator

#endif
