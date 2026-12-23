#pragma once

#include <liburing.h>

#include <uexec/container/intrusive_queue.hpp>

namespace uexec {
namespace detail {

struct operation_base {
	virtual void submit(io_uring_sqe* sqe) noexcept = 0;

	virtual void complete(io_uring_cqe* cqe) noexcept = 0;

	operation_base* next = nullptr;
};

using operation_queue = intrusive_queue<operation_base, &operation_base::next>;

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
} // namespace uexec
