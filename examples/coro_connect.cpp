#include <cstdlib>
#include <print>
#include <thread>
#include <csignal>

#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>

#include <exec/task.hpp>

#include <execution.hpp>

#include <uexec/io_context.hpp>
#include <uexec/unique_fd.hpp>
#include <uexec/operation.hpp>
#include <uexec/as_expected.hpp>

uexec::io_context* stop_me = nullptr;

void handle_signal(int) {
	stop_me->request_stop();
}

ex::task<void> make_session(uexec::io_context& ctx, uint32_t host, uint16_t port) {
	uexec::unique_fd sock{socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};
	if (not sock) {
		std::println("socket error: {}", std::strerror(errno));
		co_return;
	}

	sockaddr_in addr{};
	addr.sin_family      = AF_INET;
	addr.sin_addr.s_addr = htonl(host);
	addr.sin_port        = htons(port);

	auto res = co_await uexec::as_expected(uexec::connect(
		ctx,
		sock.get(),
		reinterpret_cast<sockaddr*>(&addr),
		socklen_t(sizeof(addr))
	));

	if (not res) {
		std::println("connect failed: {}", res.error());
		co_return;
	}

	std::println("socket connected");

	std::string msg = "hello world!";
	auto sent = co_await uexec::as_expected(uexec::send(ctx, sock.get(), msg.data(), msg.size()));
	if (not sent) {
		std::println("send failed: {}", sent.error());
		co_return;
	}

	std::println("sent {} bytes", *sent);

	std::array<uint8_t, 20> input;
	auto received = co_await uexec::as_expected(uexec::recv(ctx, sock.get(), input.data(), input.size()));
	if (not received) {
		std::println("recv failed: {}", received.error());
		co_return;
	}

	auto str = std::string_view(reinterpret_cast<const char*>(input.data()), *received);
	std::println("recv msg: {}", str);
}

auto session(uexec::io_context& ctx, uint32_t host, uint16_t port) {
	return ex::let_value(ex::just(), [&ctx, host, port] {
			return make_session(ctx, host, port);
		}) |
		ex::upon_error([](std::exception_ptr) noexcept {
			std::abort();
		});
}

int main() {
	uexec::io_context ctx(2048);
	stop_me = &ctx;
	std::signal(SIGINT, handle_signal);

	ctx.spawn(session(ctx, INADDR_LOOPBACK, 8888));
	ctx.run_until_stopped();
	return 0;
}
