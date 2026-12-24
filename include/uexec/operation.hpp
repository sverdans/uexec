#pragma once

#include <expected>
#include <functional>
#include <type_traits>
#include <utility>

#include <sys/socket.h>

#include <liburing.h>

#include <execution.hpp>

#include <uexec/types.hpp>
#include <uexec/io_context.hpp>
#include <uexec/system_error.hpp>
#include <uexec/transform_value.hpp>
#include <uexec/detail/with_context.hpp>
#include <uexec/detail/oneshot_sender.hpp>
#include <uexec/detail/multishot_sender.hpp>

namespace uexec {
namespace detail {

template <typename Result>
struct complete_cqe {
	template <ex::receiver Receiver>
	void operator()(Receiver&& receiver, const io_uring_cqe* cqe) const noexcept {
		if (cqe->res < 0) {
			ex::set_error(std::move(receiver), system_error(-cqe->res));
		} else if constexpr (std::is_void_v<Result>) {
			ex::set_value(std::move(receiver));
		} else {
			ex::set_value(std::move(receiver), static_cast<Result>(cqe->res));
		}
	}
};

template <typename Result, typename Sender>
auto transform_cqe(Sender&& sndr) noexcept {
	using error = ex::set_error_t(std::error_code);
	if constexpr (std::is_void_v<Result>) {
		return transform_value<ex::set_value_t(), error>(std::forward<Sender>(sndr), complete_cqe<void>{});
	} else {
		return transform_value<ex::set_value_t(Result), error>(std::forward<Sender>(sndr), complete_cqe<Result>{});
	}
}

struct listen_t {
	auto operator()(io_context& ctx, int fd, int backlog) const noexcept {
		return transform_cqe<void>(
			make_oneshot_sender<io_uring_prep_listen>(ctx, fd, backlog)
		);
	}
};

struct bind_t {
	auto operator()(io_context& ctx, int fd, const sockaddr* addr, socklen_t addrlen) const noexcept {
		return transform_cqe<void>(
			make_oneshot_sender<io_uring_prep_bind>(ctx, fd, addr, addrlen)
		);
	}
};

struct accept_t {
	auto operator()(io_context& ctx, int fd, sockaddr* addr, socklen_t* addrlen, int flags = 0) const noexcept {
		return transform_cqe<int>(
			make_oneshot_sender<io_uring_prep_accept>(ctx, fd, addr, addrlen, flags)
		);
	}
};

struct connect_t {
	auto operator()(io_context& ctx, int fd, const sockaddr* addr, socklen_t addrlen) const noexcept {
		return transform_cqe<void>(
			make_oneshot_sender<io_uring_prep_connect>(ctx, fd, addr, addrlen)
		);
	}
};

struct send_t {
	auto operator()(io_context& ctx, int fd, const void* buf, size_t len, int flags = 0) const noexcept {
		return transform_cqe<size_t>(
			make_oneshot_sender<io_uring_prep_send>(ctx, fd, buf, len, flags)
		);
	}
};

struct recv_t {
	auto operator()(io_context& ctx, int fd, void* buf, size_t len, int flags = 0) const noexcept {
		return transform_cqe<size_t>(
			make_oneshot_sender<io_uring_prep_recv>(ctx, fd, buf, len, flags)
		);
	}
};

struct accept_loop_t {
	template <typename Func>
	auto operator()(io_context& ctx, int fd, sockaddr *addr, socklen_t* addrlen, int flags, Func&& func) const noexcept {
		return make_multishot_sender<io_uring_prep_multishot_accept>(
			ctx,
			[cb = std::forward<Func>(func)](auto stop, io_uring_cqe* cqe) noexcept {
				if (cqe->res >= 0) {
					std::invoke(cb, stop, cqe->res);
				} else {
					std::invoke(cb, stop, std::unexpected(system_error(-cqe->res)));
				}
			},
			fd,
			addr,
			addrlen,
			flags
		);
	}

	template <typename Func>
	auto operator()(io_context& ctx, int fd, sockaddr *addr, socklen_t* addrlen, Func&& func) const noexcept {
		return operator()(ctx, fd, addr, addrlen, 0, std::forward<Func>(func));
	}

	template <typename Func>
	auto operator()(io_context& ctx, int fd, int flags, Func&& func) const noexcept {
		return operator()(ctx, fd, nullptr, 0, flags, std::forward<Func>(func));
	}

	template <typename Func>
	auto operator()(io_context& ctx, int fd, Func&& func) const noexcept {
		return operator()(ctx, fd, nullptr, 0, 0, std::forward<Func>(func));
	}
};

} // namespace detail

constexpr inline auto bind    = detail::with_context<detail::bind_t>{};
constexpr inline auto listen  = detail::with_context<detail::listen_t>{};
constexpr inline auto accept  = detail::with_context<detail::accept_t>{};
constexpr inline auto connect = detail::with_context<detail::connect_t>{};
constexpr inline auto send    = detail::with_context<detail::send_t>{};
constexpr inline auto recv    = detail::with_context<detail::recv_t>{};

constexpr inline auto accept_loop = detail::with_context<detail::accept_loop_t>{};

} // namespace uexec
