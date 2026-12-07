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
