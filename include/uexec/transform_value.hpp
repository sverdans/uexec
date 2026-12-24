#pragma once

#include <functional>
#include <type_traits>
#include <utility>

#include <execution.hpp>

#include <uexec/detail/meta.hpp>

namespace uexec {
namespace detail {

template <typename Sender, typename Func, typename... Signatures>
class transform_value_sender {
public:
	using sender_concept = ex::sender_tag;

	template <class Self, class Env>
	static consteval auto get_completion_signatures() noexcept {
		using original_signatures = ex::completion_signatures_of_t<Sender, Env>;
		return concat_signatures_t<
			remove_signatures_t<ex::set_value_t, original_signatures>,
			ex::completion_signatures<Signatures...>
		>{};
	}

	template <typename Receiver>
	class receiver {
	public:
		using receiver_concept = ex::receiver_tag;

		template <typename R>
		receiver(R&& rcvr, Func&& func) noexcept
			: _rcvr(std::forward<R>(rcvr))
			, _func(std::move(func)) {
			static_assert(std::is_nothrow_constructible_v<Receiver, R&&>);
			static_assert(std::is_nothrow_move_constructible_v<Func>);
		}

	public:
		decltype(auto) get_env() const noexcept {
			return ex::get_env(_rcvr);
		}

		template <typename... Args>
		void set_value(Args&&... args) noexcept {
			static_assert(std::is_nothrow_invocable_v<Func&, Receiver&&, Args&&...>);
			std::invoke(_func, std::move(_rcvr), std::forward<Args>(args)...);
		}

		template <typename Error>
		void set_error(Error&& error) noexcept {
			ex::set_error(std::move(_rcvr), std::forward<Error>(error));
		}

		void set_stopped() noexcept {
			ex::set_stopped(std::move(_rcvr));
		}

	private:
		Receiver _rcvr;
		[[no_unique_address]] Func _func;
	};

	template <typename S, typename F>
	transform_value_sender(S&& sndr, F&& func) noexcept
		: _sndr(std::forward<S>(sndr))
		, _func(std::forward<F>(func)) {
		static_assert(std::is_nothrow_constructible_v<Sender, S&&>);
		static_assert(std::is_nothrow_constructible_v<Func, F&&>);
	}

public:
	template <ex::receiver Receiver>
	auto connect(Receiver&& rcvr) noexcept {
		using underlying_receiver = std::remove_cvref_t<Receiver>;
		using transformed_receiver = receiver<underlying_receiver>;
		static_assert(std::is_nothrow_invocable_v<ex::connect_t, Sender&&, transformed_receiver&&>);
		return ex::connect(
			std::move(_sndr),
			transformed_receiver(
				std::forward<Receiver>(rcvr),
				std::move(_func)
			)
		);
	}

private:
	Sender _sndr;
	[[no_unique_address]] Func _func;
};

template <typename... Signatures>
struct transform_value_t {
	template <ex::sender Sender, typename Func>
	auto operator()(Sender&& sndr, Func&& func) const noexcept {
		using sender_type = transform_value_sender<std::decay_t<Sender>, std::decay_t<Func>, Signatures...>;
		return sender_type(std::forward<Sender>(sndr), std::forward<Func>(func));
	}
};

} // namespace detail

template <typename... Signatures>
constexpr inline auto transform_value = detail::transform_value_t<Signatures...>{};

} // namespace uexec
