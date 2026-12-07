#pragma once

#include <concepts>
#include <exception>
#include <expected>
#include <type_traits>
#include <utility>

#include <execution.hpp>

#include <uexec/detail/meta.hpp>

namespace uexec {
namespace detail {

template <typename Sender>
class as_expected_sender {
public:
	using sender_concept = ex::sender_tag;

	template <typename Env>
	using expected_type = std::expected<
		sender_value_t<Sender, Env>,
		sender_error_t<Sender, Env>
	>;

public:
	template <typename Self, typename Env>
	static consteval auto get_completion_signatures() noexcept {
		return ex::completion_signatures<
			ex::set_value_t(expected_type<Env>),
			ex::set_stopped_t()
		>{};
	}

	template <typename S>
	explicit as_expected_sender(S&& sndr) noexcept
		: _sndr(std::forward<S>(sndr)) {
		static_assert(std::is_nothrow_constructible_v<Sender, S&&>);
	}

	template <typename Receiver>
	class receiver {
	public:
		using receiver_concept = ex::receiver_tag;

		using env_t = ex::env_of_t<Receiver>;
		using value_t = expected_type<env_t>;

		receiver(Receiver&& rcvr) noexcept
			: _rcvr(std::move(rcvr)) {
			static_assert(std::is_nothrow_move_constructible_v<Receiver>);
		}

		template <typename... Vs>
		void set_value(Vs&&... vs) noexcept {
			static_assert(std::is_nothrow_constructible_v<value_t, std::in_place_t, Vs&&...>);
			ex::set_value(
				std::move(_rcvr),
				value_t(std::in_place, std::forward<Vs>(vs)...)
			);
		}

		template <typename E>
		void set_error(E&& error) noexcept {
			static_assert(std::is_nothrow_constructible_v<value_t, std::unexpect_t, E&&>);
			ex::set_value(
				std::move(_rcvr),
				value_t(std::unexpect, std::forward<E>(error))
			);
		}

		void set_stopped() noexcept { ex::set_stopped(std::move(_rcvr)); }

		env_t get_env() const noexcept { return ex::get_env(_rcvr); }

	private:
		Receiver _rcvr;
	};

	template <ex::receiver Receiver>
	auto connect(Receiver&& rcvr) noexcept {
		using underlying_receiver = std::remove_cvref_t<Receiver>;
		using transformed_receiver = receiver<underlying_receiver>;
		static_assert(std::is_nothrow_constructible_v<underlying_receiver, Receiver&&>);
		static_assert(std::is_nothrow_invocable_v<ex::connect_t, Sender&&, transformed_receiver&&>);
		return ex::connect(
			std::move(_sndr),
			transformed_receiver(std::forward<Receiver>(rcvr))
		);
	}

private:
	Sender _sndr;
};

} // namespace detail

struct as_expected_t {
	template <ex::sender Sender>
	ex::sender auto operator()(Sender&& sndr) const noexcept {
		using sender_type = std::remove_cvref_t<Sender>;
		return detail::as_expected_sender<sender_type>(std::forward<Sender>(sndr));
	}
};

constexpr inline as_expected_t as_expected{};

} // namespace uexec
