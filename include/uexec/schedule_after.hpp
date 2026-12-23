#pragma once

#include <optional>
#include <type_traits>
#include <utility>

#include <execution.hpp>

#include <uexec/time.hpp>
#include <uexec/io_context.hpp>
#include <uexec/detail/with_context.hpp>

namespace uexec {
namespace detail {

class schedule_after_sender {
public:
	using sender_concept = ex::sender_tag;

	template <class Self, class Env>
	static consteval auto get_completion_signatures() noexcept {
		return ex::completion_signatures<
			ex::set_value_t(),
			ex::set_stopped_t()
		>{};
	}

	schedule_after_sender(io_context& ctx, duration interval) noexcept
		: _ctx(ctx)
		, _duration(interval) {}

private:
	template <typename Receiver>
	class operation_state final : public timer_base {
	public:
		struct cancel_callback {
			void operator()() const noexcept { op->cancel(); }

			operation_state* op;
		};

		template <typename R>
		operation_state(io_context& ctx, duration interval, R&& rcvr)
			: _ctx(ctx)
			, _duration(interval)
			, _rcvr(std::forward<R>(rcvr)) {}

		void start() noexcept {
			auto token = ex::get_stop_token(ex::get_env(_rcvr));
			if (token.stop_requested()) [[unlikely]] {
				ex::set_stopped(std::move(_rcvr));
				return;
			}

			deadline = time_after(steady_clock::now(), _duration);
			io_context_access::submit(_ctx, this);
			_cancellation.emplace(token, cancel_callback{this});
		}

		void complete() noexcept override {
			_cancellation.reset();
			ex::set_value(std::move(_rcvr));
		}

		void cancel() noexcept {
			_cancellation.reset();
			io_context_access::erase(_ctx, this);
			ex::set_stopped(std::move(_rcvr));
		}

	private:
		using token_t = ex::stop_token_of_t<ex::env_of_t<Receiver>>;
		using stop_callback_t = ex::stop_callback_for_t<token_t, cancel_callback>;

		io_context& _ctx;
		duration _duration;
		Receiver _rcvr;
		std::optional<stop_callback_t> _cancellation;
	};

public:
	template <ex::receiver Receiver>
	auto connect(Receiver&& rcvr) const
		noexcept(std::is_nothrow_constructible_v<std::remove_cvref_t<Receiver>, Receiver&&>) {
		using receiver_type = std::remove_cvref_t<Receiver>;
		return operation_state<receiver_type>(_ctx, _duration, std::forward<Receiver>(rcvr));
	}

private:
	io_context& _ctx;
	duration _duration;
};

struct schedule_after_t {
	auto operator()(io_context& ctx, duration interval) const noexcept {
		return schedule_after_sender(ctx, interval);
	}
};

} // namespace detail

constexpr inline auto schedule_after = detail::with_context<detail::schedule_after_t>{};

} // namespace uexec
