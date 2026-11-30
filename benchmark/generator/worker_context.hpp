#pragma once

#include <exception>
#include <utility>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

#include <common/asio.hpp>
#include <generator/config.hpp>
#include <generator/result.hpp>

namespace benchmark {

class worker_context final {
public:
	explicit worker_context(worker_config config)
		: cfg(std::move(config)) {
		result.latencies.reserve(cfg.send_count);
	}

public:
	void spawn(asio::awaitable<void> task) {
		asio::co_spawn(io, std::move(task), [](std::exception_ptr error) {
			if (error) {
				std::rethrow_exception(error);
			}
		});
	}

public:
	const worker_config cfg;
	worker_result result;
	asio::io_context io{1};
};

} // namespace benchmark
