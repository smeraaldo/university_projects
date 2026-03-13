#ifndef INVOKE_FORALL_H
#define INVOKE_FORALL_H

#include <array>
#include <concepts>
#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace detail {
    // Typ zastępujący void jako wynik pojedynczego wywołania
    struct Void {};

    // Owijacz dla protect_arg
    template <typename T>
    struct ProtectedArgWrapper {
        using stored_type = T;

        T value;
    };

    template <typename T>
    struct IsProtected : std::false_type {};

    template <typename T>
    struct IsProtected<ProtectedArgWrapper<T>> : std::true_type {};

    template <typename T>
    inline constexpr bool is_protected_v =
        IsProtected<std::remove_cvref_t<T>>::value;

    // Typ krotkowy: istnieje std::tuple_size<T>::type, dziedziczący z
    // std::integral_constant
    template <typename T>
    concept TupleLike = requires {
        typename std::tuple_size<std::remove_cvref_t<T>>::type;
    } && std::derived_from<
            std::tuple_size<std::remove_cvref_t<T>>,
            std::integral_constant<std::size_t, 
                                std::tuple_size_v<std::remove_cvref_t<T>>>
        >;

    template <typename T, typename Seq>
    inline constexpr bool check_all_gets_v = false;

    template <typename T, std::size_t... Is>
    inline constexpr bool check_all_gets_v<T, std::index_sequence<Is...>> =
        (requires(T&& t) { std::get<Is>(std::forward<T>(t)); } && ...);

    // Argument "wyciągalny": krotkowy i nie-chroniony (nie z protect_arg) 
    // oraz pozwala std::get
    template <typename T>
    concept GettableArg =
        TupleLike<T> &&
        !is_protected_v<T> &&
        check_all_gets_v<T, 
            std::make_index_sequence<std::tuple_size_v<std::remove_cvref_t<T>>>>;

    // Arność krotki: 0 dla nie-gettable, tuple_size dla gettable
    template <typename T>
    struct Arity {
        static constexpr std::size_t value{};
    };

    template <typename T>
    requires GettableArg<T>
    struct Arity<T> {
        static constexpr std::size_t value =
            std::tuple_size_v<std::remove_cvref_t<T>>;
    };

    template <typename T>
    inline constexpr std::size_t arity_v = Arity<T>::value;

    // Wybór argumentu do i-tego wywołania:
    template <std::size_t I, std::size_t Total, typename Arg>
    constexpr decltype(auto) select_arg_at(Arg&& arg) {
        if constexpr (GettableArg<Arg>)
            return std::get<I>(std::forward<Arg>(arg));
        else {
            constexpr bool needs_copy{ !std::is_lvalue_reference_v<Arg> &&
                (I < Total - 1) };

            if constexpr (is_protected_v<Arg>) {
                using StoredType = 
                    typename std::remove_reference_t<Arg>::stored_type;

                if constexpr (needs_copy)
                    return StoredType(arg.value);
                else
                    return std::forward<StoredType>(arg.value);
            } else {
                if constexpr (needs_copy)
                    return static_cast<std::decay_t<Arg>>(arg);
                else
                    return std::forward<Arg>(arg);
            }
        }
    }

    // Odwinięcie argumentu w prostym przypadku (bez krotek)
    template <typename Arg>
    constexpr decltype(auto) unwrap_simple(Arg&& arg) {
        if constexpr (is_protected_v<Arg>) {
            using StoredType = 
                typename std::remove_reference_t<Arg>::stored_type;

            return std::forward<StoredType>(arg.value);
        } else 
            return std::forward<Arg>(arg);
    }

    // Pojedyncze std::invoke dla indeksu I na całej paczce Args...
    template <std::size_t I, std::size_t Total, typename... Args>
    constexpr decltype(auto) invoke_at(Args&&... args) {
        using InvokeType =
            decltype(std::invoke(select_arg_at<I, Total>(std::forward<Args>(args))...));

        if constexpr (std::is_void_v<InvokeType>) {
            std::invoke(select_arg_at<I, Total>(std::forward<Args>(args))...);

            return Void{};
        } else if constexpr (std::is_lvalue_reference_v<InvokeType>)
            return std::invoke(select_arg_at<I, Total>(std::forward<Args>(args))...);
        else {
            // Unikamy wiszących referencji
            using ResultType = std::remove_reference_t<InvokeType>;

            return static_cast<ResultType>(
                std::invoke(select_arg_at<I, Total>(std::forward<Args>(args))...));
        }
    }

    template <std::size_t Index, std::size_t Total, typename... Args>
    constexpr decltype(auto) invoke_at_helper(Args&&... args) {
        return invoke_at<Index, Total>(std::forward<Args>(args)...);
    }

    // Czy wszystkie typy są jednakowe
    template <typename... Ts>
    struct AllSameForArray;

    template <typename First, typename... Rest>
    struct AllSameForArray<First, Rest...> {
        static constexpr bool value =
            (std::is_same_v<First, Rest> && ...) && 
            !std::is_reference_v<First> && 
            !std::is_void_v<First>;
    };

    template <>
    struct AllSameForArray<> {
        static constexpr bool value = true;
    };

    // Implementacja dla przypadku krotkowego
    template <std::size_t... Is, typename... Args>
    constexpr decltype(auto) invoke_forall_impl(std::index_sequence<Is...>,
                                                Args&&... args) {
        constexpr std::size_t N{ sizeof...(Is) };

        using FirstResultType =
            decltype(invoke_at_helper<0, N>(std::forward<Args>(args)...));

        if constexpr (AllSameForArray<decltype(
                          invoke_at_helper<Is, N>(
                              std::forward<Args>(args)...))...>::value) {
            // Wszystkie wyniki "zgodne" -> zwracamy std::array
            return std::array<FirstResultType, sizeof...(Is)>{
                invoke_at_helper<Is, N>(
                    std::forward<Args>(args)...)...
                };
        } else {
            // Różne typy wyników -> zwracamy std::tuple
            return std::tuple<decltype(
                invoke_at_helper<Is, N>(std::forward<Args>(args)...))...>{
                invoke_at_helper<Is, N>(std::forward<Args>(args)...)...
            };
        }
    }

} // namespace detail

// protect_arg opakowuje argument, żeby nie traktować go jako krotkę
template <typename T>
constexpr auto protect_arg(T&& arg) {
    return detail::ProtectedArgWrapper<T>{ std::forward<T>(arg) };
}

// Główna funkcja
template <typename... Args>
requires (sizeof...(Args) >= 1)
constexpr decltype(auto) invoke_forall(Args&&... args) {
    constexpr bool has_gettable{ (detail::GettableArg<Args> || ...) };

    if constexpr (!has_gettable) {
        // Brak argumentów krotkowych -> pojedyncze std::invoke
        using InvokeType = decltype(
            std::invoke(detail::unwrap_simple(std::forward<Args>(args))...));

        if constexpr (std::is_void_v<InvokeType>) {
            std::invoke(detail::unwrap_simple(std::forward<Args>(args))...);

            return;
        } else
            return std::invoke(
                detail::unwrap_simple(std::forward<Args>(args))...
            );
    } else {
        // Co najmniej jeden argument krotkowy
        constexpr std::size_t common_arity{ []() constexpr {
            std::size_t m{};
            
            // m := maksymalna arność ze wszystkich krotek
            ((m = (detail::arity_v<Args> > m ? detail::arity_v<Args> : m)),
             ...);

            return m;
        }() };

        // Wszystkie gettable muszą mieć tę samą arność
        constexpr bool is_consistent{
            ((!detail::GettableArg<Args> ||
              detail::arity_v<Args> == common_arity) &&
             ...) };
        static_assert(is_consistent,
                      "All gettable arguments must have the same size");

        if constexpr (common_arity == 0) {
            // Puste krotki -> zero wywołań
            return std::tuple<>{};
        } else
            return detail::invoke_forall_impl(
                std::make_index_sequence<common_arity>{},
                std::forward<Args>(args)...);
    }
}

#endif // INVOKE_FORALL_H