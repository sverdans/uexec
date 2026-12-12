#include <array>
#include <cerrno>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

#include <execution.hpp>

#include <uexec/as_expected.hpp>
#include <uexec/operation.hpp>
#include <uexec/system_error.hpp>
#include <uexec/unique_fd.hpp>
#include <uexec/io_context.hpp>

#include <common/asio.hpp>
#include <common/log.hpp>
#include <common/program_options.hpp>
#include <common/thread_affinity.hpp>
#include <common/static_buffer.hpp>
#include <common/tcp_listener.hpp>

namespace benchmark {

struct echo_params {
	static echo_params from_options(const po::variables_map& vars) {
		const auto& address = vars["listen"].as<std::string>();
		return echo_params{
			.addr = ip::make_address_v4(address),
			.port = vars["port"].as<uint16_t>(),
			.cpu  = (vars.count("cpu")
				? std::optional(vars["cpu"].as<uint16_t>())
				: std::nullopt)
		};
	}

	ip::address_v4 addr;
	uint16_t port;
	std::optional<uint16_t> cpu;
};

using namespace uexec;

class socket {
public:
	socket(io_context& ctx, unique_fd fd) noexcept
		: _fd(std::move(fd))
		, _ctx(ctx) {}

	auto accept() noexcept {
		return ex::then(
			uexec::accept(_ctx, _fd.get(), nullptr, nullptr, SOCK_CLOEXEC),
			[](int fd) noexcept { return unique_fd{fd}; }
		);
	}

	auto recv(void* buf, size_t len, int flags = 0) noexcept {
		return uexec::recv(_ctx, _fd.get(), buf, len, flags);
	}

	auto send(const void* buf, size_t len, int flags = 0) noexcept {
		return uexec::send(_ctx, _fd.get(), buf, len, flags);
	}

private:
	unique_fd _fd;
	io_context& _ctx;
};

ex::task<void> echo_session(socket sock) {
	static_buffer buffer;
	while (true) {
		auto received = co_await as_expected(sock.recv(buffer.data(), buffer.size()));
		if (not received || *received == 0) {
			co_return;
		}

		size_t offset = 0;
		while (offset < *received) {
			auto sent = co_await as_expected(sock.send(buffer.data() + offset, *received - offset, MSG_NOSIGNAL));
			if (not sent || *sent == 0) {
				co_return;
			}
			offset += *sent;
		}
	}
}

ex::task<void> serve(uexec::io_context& ctx, socket& listener) {
	while (true) {
		auto accepted = co_await as_expected(listener.accept());
		if (not accepted) {
			throw std::system_error(accepted.error(), "accept");
		}

		auto client = std::move(*accepted);
		set_tcp_nodelay(client.get());

		ctx.spawn(
			ex::just(socket{ctx, std::move(client)}) |
			ex::let_value([](socket& sock) {
				return echo_session(std::move(sock));
			}) |
			ex::upon_error([](std::exception_ptr) noexcept {
				WARN("echo session failed");
			})
		);
	}
}

} // namespace benchmark

int main(int argc, char** argv) try {
	using namespace benchmark;

	po::options_description options("TCP echo options");
	options.add_options()
		("help,h", "show available options")
		("listen", po::value<std::string>()->default_value("127.0.0.1"), "IPv4 address to listen on")
		("port"  , po::value<uint16_t>()->default_value(8888)          , "TCP port to listen on")
		("cpu"   , po::value<uint16_t>()                               , "pin the server thread to this CPU");

	const auto values = parse_options(argc, argv, options);
	if (values.count("help")) {
		print_help(options);
		return EXIT_SUCCESS;
	}

	const auto [addr, port, cpu] = echo_params::from_options(values);
	if (cpu) {
		set_thread_affinity(*cpu);
		INFO("thread pinned to cpu {}", *cpu);
	}

	uexec::io_context ctx(2048);
	auto listener = benchmark::socket{ctx, open_listener(addr, port)};
	INFO("listening on {}:{}", addr.to_string(), port);

	ctx.spawn(
		ex::just() |
		ex::let_value([&] { return serve(ctx, listener); }) |
		ex::upon_error([&ctx](std::exception_ptr error) noexcept {
			try {
				std::rethrow_exception(error);
			} catch (const std::exception& exception) {
				WARN("server failed: {}", exception.what());
			} catch (...) {
				WARN("server failed with unknown error");
			}
			ctx.request_stop();
		})
	);

	ctx.run_until_stopped();
	return EXIT_SUCCESS;
} catch (const std::exception& e) {
	WARN("failed with error: {}", e.what());
	return EXIT_FAILURE;
}
