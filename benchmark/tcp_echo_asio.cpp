#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include <boost/asio.hpp>

#include <common/asio.hpp>
#include <common/log.hpp>
#include <common/program_options.hpp>
#include <common/thread_affinity.hpp>
#include <common/static_buffer.hpp>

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

asio::awaitable<void> echo_session(tcp::socket socket) {
	static_buffer buffer;
	boost::system::error_code error;
	while (true) {
		const auto received = co_await socket.async_read_some(asio::buffer(buffer), asio::redirect_error(asio::use_awaitable, error));
		if (error || received == 0) {
			co_return;
		}

		size_t offset = 0;
		while (offset < received) {
			const auto sent = co_await socket.async_write_some(
				asio::buffer(buffer.data() + offset, received - offset),
				asio::redirect_error(asio::use_awaitable, error)
			);
			if (error || sent == 0) {
				co_return;
			}
			offset += sent;
		}
	}
}

void propagate_error(std::exception_ptr error) {
	if (error) {
		std::rethrow_exception(error);
	}
}

asio::awaitable<void> serve(tcp::acceptor& listener) {
	while (true) {
		auto socket = co_await listener.async_accept(asio::use_awaitable);
		socket.set_option(tcp::no_delay(true));
		asio::co_spawn(
			listener.get_executor(),
			echo_session(std::move(socket)),
			propagate_error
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

	asio::io_context ctx(1);
	tcp::acceptor listener(ctx, tcp::v4());
	listener.set_option(tcp::acceptor::reuse_address(true));
	listener.bind(tcp::endpoint{addr, port});
	listener.listen(asio::socket_base::max_listen_connections);

	asio::co_spawn(ctx, serve(listener), propagate_error);
	const auto endpoint = listener.local_endpoint();
	INFO("listening on {}:{}", endpoint.address().to_string(), endpoint.port());
	ctx.run();
	return EXIT_SUCCESS;
} catch (const std::exception& exception) {
	WARN("{}", exception.what());
	return EXIT_FAILURE;
}
