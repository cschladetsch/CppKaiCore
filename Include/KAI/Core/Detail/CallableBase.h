#pragma once

#include <KAI/Core/Config/Base.h>
#include <KAI/Core/Meta/Base.h>
#include <KAI/Core/Pointer.h>
#include <KAI/Core/Type/Deref.h>

#include <tuple>

#include "KAI/Core/RootType.h"

KAI_BEGIN

namespace detail {
// using namespace std; // removed: pollutes kai namespace
using namespace meta;

template <typename F, typename Tuple, size_t... I>
decltype(auto) CallFunImpl(F f, Tuple&& t, std::index_sequence<I...> /*unused*/)
{
    return std::forward<F>(f)(std::get<I>(std::forward<Tuple>(t))...);
}

// invoke a function with any arity given arguments in a tuple
template <typename F, typename Tuple>
decltype(auto) CallFun(F f, Tuple &&t) {
    using idx = std::make_index_sequence<std::tuple_size_v<std::decay_t<Tuple>>>;
    return CallFunImpl(std::forward<F>(f), std::forward<Tuple>(t), idx{});
}

template <class Q, typename F, typename Tuple, size_t... I>
decltype(auto) CallMethodImpl(Q& q, F f, Tuple&& t, std::index_sequence<I...> /*unused*/)
{
    auto m = std::forward<F>(f);
    return (q.*m)(std::get<I>(std::forward<Tuple>(t))...);
}

// invoke a method of any arity given arguments in a tuple
template <class Q, typename F, typename Tuple>
decltype(auto) CallMethod(Q &q, F f, Tuple &&t) {
    using idx = std::make_index_sequence<std::tuple_size_v<std::decay_t<Tuple>>>;
    return CallMethodImpl(q, std::forward<F>(f), std::forward<Tuple>(t), idx{});
}

template <class T>
struct MakeAssignment {
    static void Perform(T& a, const Object& b)
    {
        a = Deref<T>(b);
    }
};

template <class T>
struct MakeAssignment<Pointer<T>> {
    static void Perform(Pointer<T>& a, const Object& b)
    {
        a = b;
    }
};

template <class T>
struct MakeAssignment<ConstPointer<T>> : MakeAssignment<T> {};

// pull arguments into a tuple, recursively
template <int N>
struct Add {
    template <class... Args>
    static void Arg(Stack &input, std::tuple<Args...> &args) {
        using Ty = typename RootType<decltype(std::get<N>(args))>::Type;
        Object back = input.Top();
        input.Pop();
        MakeAssignment<Ty>::Perform(std::get<N>(args), back);
        Add<N - 1>::Arg(input, args);
    }
};

// pull last argument
template <>
struct Add<0> {
    template <class... Args>
    static void Arg(Stack &input, std::tuple<Args...> &args) {
        using Ty = typename RootType<decltype(std::get<0>(args))>::Type;
        Object back = input.Top();
        input.Pop();
        MakeAssignment<Ty>::Perform(std::get<0>(args), back);
    }
};
template <>
struct Add<-1> {
    template <class... Args>
    static void Arg(Stack &input, std::tuple<Args...> &args) {}
};
}  // namespace detail

KAI_END
