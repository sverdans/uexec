#pragma once

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include <execution.hpp>

namespace uexec {
namespace detail {

template <ex::sender Sender, ex::receiver Receiver>
using connect_type = decltype(ex::connect(std::declval<Sender>(), std::declval<Receiver>()));

template <typename Receiver>
using stop_token_t = ex::stop_token_of_t<ex::env_of_t<Receiver>>;

// completion signatures

template <typename Tag, typename Completions, typename... Kept>
struct remove_signatures;

template <typename Tag, typename... Kept>
struct remove_signatures<Tag, ex::completion_signatures<>, Kept...> {
	using type = ex::completion_signatures<Kept...>;
};

template <typename Tag, typename Head, typename... Args, typename... Tail, typename... Kept>
struct remove_signatures<Tag, ex::completion_signatures<Head(Args...), Tail...>, Kept...>
	: std::conditional_t<
		std::is_same_v<Tag, Head>,
		remove_signatures<Tag, ex::completion_signatures<Tail...>, Kept...>,
		remove_signatures<Tag, ex::completion_signatures<Tail...>, Kept..., Head(Args...)>
	> {};

template <typename Tag, typename Completions>
using remove_signatures_t = typename remove_signatures<Tag, Completions>::type;

template <typename Acc, typename... Completions>
struct concat_signatures;

template <typename Acc>
struct concat_signatures<Acc> {
	using type = Acc;
};

template <typename Acc, typename... Rest>
struct concat_signatures<Acc, ex::completion_signatures<>, Rest...>
	: concat_signatures<Acc, Rest...> {};

template <typename... Kept, typename Head, typename... Tail, typename... Rest>
struct concat_signatures<ex::completion_signatures<Kept...>, ex::completion_signatures<Head, Tail...>, Rest...>
	: concat_signatures<
		std::conditional_t<
			(std::is_same_v<Head, Kept> || ...),
			ex::completion_signatures<Kept...>,
			ex::completion_signatures<Kept..., Head>
		>,
		ex::completion_signatures<Tail...>,
		Rest...
	> {};

template <typename... Completions>
using concat_signatures_t = typename concat_signatures<ex::completion_signatures<>, Completions...>::type;

// value helpers

template <typename V>
struct unpacked_value_count {};

template <typename... Vs>
struct unpacked_value_count<std::variant<std::tuple<Vs...>>> : std::integral_constant<size_t, sizeof...(Vs)> {};

template <typename V>
struct unpacked_value_type {};

template <typename V>
struct unpacked_value_type<std::variant<std::tuple<V>>> { using type = V; };

template <>
struct unpacked_value_type<std::variant<std::tuple<>>> { using type = void; };

template <typename Sender, typename Env = ex::env<>>
struct sender_value_count : unpacked_value_count<ex::value_types_of_t<Sender, Env>> {};

template <typename Sender, size_t Count, typename Env = ex::env<>>
concept exact_value_count = (sender_value_count<Sender, Env>::value == Count);

template <typename Sender, typename Env = ex::env<>>
struct sender_value : unpacked_value_type<ex::value_types_of_t<Sender, Env>> {};

template <typename Sender, typename Env = ex::env<>>
using sender_value_t = sender_value<Sender, Env>::type;

// error helpers

template <typename Errors>
struct unpacked_error_count {};

template <typename... Es>
struct unpacked_error_count<std::variant<Es...>> : std::integral_constant<size_t, sizeof...(Es)> {};

template <typename Errors>
struct unpacked_error_type {};

template <typename E>
struct unpacked_error_type<std::variant<E>> { using type = E; };

template <typename Sender, typename Env = ex::env<>>
struct sender_error_count : unpacked_error_count<ex::error_types_of_t<Sender, Env>> {};

template <typename Sender, typename Env = ex::env<>>
	requires ex::sender_in<Sender, Env>
struct sender_error : unpacked_error_type<ex::error_types_of_t<Sender, Env>> {};

template <typename Sender, typename Env = ex::env<>>
using sender_error_t = sender_error<Sender, Env>::type;

} // namespace detail
} // namespace uexec
