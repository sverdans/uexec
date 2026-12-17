#pragma once

#include <concepts>
#include <tuple>
#include <type_traits>
#include <utility>

#include <execution.hpp>

#include <uexec/io_context.hpp>

namespace uexec {
namespace detail {

template <typename Factory>
struct with_context : public Factory {
	using Factory::operator();

	template <typename First>
	static constexpr bool is_not_io_context = not std::same_as<std::remove_cvref_t<First>, io_context>;

	template <typename First, typename... Rest>
	requires (is_not_io_context<First>)
	auto operator()(First&& first, Rest&&... rest) const noexcept {
		using tuple_t = std::tuple<
			std::decay_t<First>,
			std::decay_t<Rest>...
		>;

		return ex::read_env(ex::get_start_scheduler) |
			ex::let_value(
				[args = tuple_t(std::forward<First>(first), std::forward<Rest>(rest)...)]
				(auto sched) noexcept {
					return std::apply(
						[&](auto&&... unpacked) noexcept {
							constexpr Factory derived{};
							return derived(sched.context(), std::forward<decltype(unpacked)>(unpacked)...);
						},
						std::move(args)
					);
				}
			);
	}
};

} // namespace detail
} // namespace uexec
