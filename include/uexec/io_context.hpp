#pragma once

#include <chrono>
#include <functional>
#include <utility>

#include <liburing.h>

#include <execution.hpp>

#include <uexec/types.hpp>
#include <uexec/scheduler.hpp>
#include <uexec/system_error.hpp>
#include <uexec/detail/join_receiver.hpp>
#include <uexec/container/intrusive_queue.hpp>

namespace uexec {

struct operation_base {
	virtual void submit(io_uring_sqe* sqe) noexcept = 0;

	virtual void complete(io_uring_cqe* cqe) noexcept = 0;

	operation_base* next = nullptr;
};

namespace detail {

template <typename Rep, typename Period>
constexpr __kernel_timespec as_kernel_timespec(std::chrono::duration<Rep, Period> duration) {
	auto sec  = std::chrono::floor<std::chrono::seconds>(duration);
	auto nsec = std::chrono::duration_cast<std::chrono::nanoseconds>(duration - sec);
	return {
		.tv_sec  = sec.count(),
		.tv_nsec = nsec.count(),
	};
}

struct empty_operation final : public operation_base {
	void submit(io_uring_sqe*) noexcept {}

	void complete(io_uring_cqe*) noexcept {}
};

inline void ignore_cqe(io_uring_sqe* sqe) noexcept {
	static constinit empty_operation empty_op{};
	io_uring_sqe_set_data(sqe, &empty_op);
	sqe->flags |= IOSQE_CQE_SKIP_SUCCESS;
}

inline void prep_nop_sqe(io_uring_sqe* sqe) noexcept {
	io_uring_prep_nop(sqe);
	ignore_cqe(sqe);
}

} // namespace detail

class io_context final {
	using operation_queue = intrusive_queue<operation_base, &operation_base::next>;

public:
	using scheduler = eager_scheduler<io_context>;

	explicit io_context(size_t entries)
		: _entries(entries) {
		int res = io_uring_queue_init(static_cast<unsigned>(entries), &_uring, 0);
		throw_system_error_if(res < 0, -res);
	}

	io_context(const io_context&) = delete;

	io_context& operator=(const io_context&) = delete;

	io_context(io_context&&) = delete;

	io_context& operator=(io_context&&) = delete;

	~io_context() {
		io_uring_queue_exit(&_uring);
	}

public:
	scheduler get_scheduler() noexcept { return scheduler(*this); }

	void submit(operation_base* op) noexcept { _operations.push(op); }

	bool cancel(operation_base* op) noexcept { return _operations.erase(op); }

	void request_stop() {
		if (not _stop_requested) {
			_stop_requested = true;
			_scope.request_stop();
			_scope.close();
		}
	}

	void run_until_stopped() {
		run_until([this] { return _stop_requested; });

		bool joined = false;
		auto op = ex::connect(_scope.join(), detail::join_receiver(get_scheduler(), joined));
		ex::start(op);

		run_until([&joined] { return joined; });
	}

private:
	template <typename Pred>
	void run_until(Pred&& done) {
		while (not std::invoke(done)) {
			process_submissions();
			process_completions(_operations.empty());
		}
	}

	size_t process_submissions() noexcept {
		size_t submissions = 0;
		for (; submissions < _batch_count; ++submissions) {
			operation_base* op = _operations.front();
			if (not op) {
				break;
			}

			io_uring_sqe* sqe = io_uring_get_sqe(&_uring);
			if (not sqe) [[unlikely]] {
				break;
			}

			_operations.pop();
			op->submit(sqe);
		}

		io_uring_submit(&_uring);
		return submissions;
	}

	size_t process_completions(bool block) {
		io_uring_cqe* cqe;
		if (block) {
			using namespace std::chrono_literals;
			auto timeout = detail::as_kernel_timespec(1ms);
			io_uring_wait_cqe_timeout(&_uring, &cqe, &timeout);
		}

		unsigned head;
		unsigned count = 0;

		io_uring_for_each_cqe(&_uring, head, cqe) {
			++count;
			static_cast<operation_base*>(io_uring_cqe_get_data(cqe))->complete(cqe);
		}

		io_uring_cq_advance(&_uring, count);
		return count;
	}

public:
	template <ex::sender Sender>
	void spawn(Sender&& sndr) {
		ex::spawn(
			ex::starts_on(get_scheduler(), std::forward<Sender>(sndr)),
			_scope.get_token()
		);
	}

private:
	io_uring _uring{};
	size_t _entries;
	size_t _batch_count = 32;
	operation_queue _operations;
	bool _stop_requested = false;
	ex::counting_scope _scope;
};

} // namespace uexec
