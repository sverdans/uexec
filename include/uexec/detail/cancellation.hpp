#pragma once

#include <optional>

#include <liburing.h>

#include <execution.hpp>

#include <uexec/io_context.hpp>

namespace uexec {
namespace detail {

enum class cancellation_state {
	initial,
	pending,
	submitted
};

template <ex::stoppable_token StopToken>
class cancellation final : public operation_base {
private:
	using state_t = cancellation_state;

	struct cancel_callback {
		void operator()() const noexcept { op.request_stop(); }

		cancellation& op;
	};

	using stop_callback_t = ex::stop_callback_for_t<StopToken, cancel_callback>;

public:
	class stop_handle {
	public:
		explicit stop_handle(cancellation& op) noexcept : _op(op) {}

		void request_stop() const noexcept { _op.request_stop(); }

		bool stop_requested() const noexcept { return _op.requested(); }

	private:
		cancellation& _op;
	};

	stop_handle get_handle() noexcept { return stop_handle(*this); }

	void enable(StopToken token, io_context& ctx, operation_base* target) noexcept {
		_ctx = &ctx;
		_target = target;
		_cb.emplace(token, cancel_callback{*this});
	}

	// returns true if cancellation was submitted by io_context
	bool disable() noexcept {
		_cb.reset();
		if (_state == state_t::pending) [[unlikely]] {
			io_context_access::cancel(*_ctx, this);
			return false;
		}
		return _state == state_t::submitted;
	}

	bool requested() const noexcept { return _state != state_t::initial; }

public:
	void request_stop() noexcept {
		// TODO: продумать изменения для многопоточного контекста
		if (_state == state_t::initial) {
			_state = state_t::pending;
			io_context_access::submit(*_ctx, this);
		}
	}

	void submit(io_uring_sqe* sqe) noexcept {
		// Возможные сценарии отмены операции:
		// 1. сначала формируется cqe cancel_operation, cqe целевой операции вернётся с кодом ECANCEL
		// 2. сначала формируется cqe целевой операции, cqe cancel_operation будет содержать код ошибки
		// заключения:
		// - невозможно продолжить граф исполнения для сценария 2, так как cancel_operation будет уничтожен;
		// - если отмена прошла штатно, то анализировать cqe cancel_operation нет необходимости,
		//   так как cqe целевой операции будет содержать errc ECANCEL.
		_state = cancellation_state::submitted;
		io_uring_prep_cancel(sqe, _target, 0);
		ignore_cqe(sqe);
	}

	void complete(io_uring_cqe*) noexcept {}

private:
	io_context* _ctx = nullptr;
	void* _target    = nullptr;
	state_t _state   = state_t::initial;
	std::optional<stop_callback_t> _cb;
};

} // namespace detail
} // namespace uexec
