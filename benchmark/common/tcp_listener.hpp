#pragma once

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

#include <cerrno>
#include <cstdint>
#include <system_error>

#include <uexec/system_error.hpp>
#include <uexec/unique_fd.hpp>

#include <common/asio.hpp>

namespace benchmark {

inline void set_tcp_nodelay(int fd) {
	const int enabled = 1;
	if (::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &enabled, sizeof(enabled)) < 0) {
		throw std::system_error(uexec::system_error(errno), "TCP_NODELAY");
	}
}

inline uexec::unique_fd open_listener(ip::address_v4 addr, uint16_t port) {
	uexec::unique_fd listener{::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, IPPROTO_TCP)};
	if (not listener) {
		throw std::system_error(uexec::system_error(errno), "socket");
	}

	const int enabled = 1;
	int result = ::setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));
	if (result < 0) {
		throw std::system_error(uexec::system_error(errno), "SO_REUSEADDR");
	}

	sockaddr_in endpoint{};
	endpoint.sin_family = AF_INET;
	endpoint.sin_addr.s_addr = htonl(addr.to_uint());
	endpoint.sin_port = htons(port);
	result = ::bind(listener.get(), reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint));
	if (result < 0) {
		throw std::system_error(uexec::system_error(errno), "bind");
	}

	result = ::listen(listener.get(), SOMAXCONN);
	if (result < 0) {
		throw std::system_error(uexec::system_error(errno), "listen");
	}

	return listener;
}

} // namespace benchmark
