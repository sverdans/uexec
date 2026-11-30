#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <boost/system/error_code.hpp>

#include <common/asio.hpp>
#include <common/program_options.hpp>
#include <generator/send_queue.hpp>
#include <generator/time.hpp>

namespace benchmark {

struct worker_config {
	uint16_t cpu;
	size_t send_count;
	size_t send_payload;
	size_t batch_size;
	double send_rate;
	size_t clients_count;
	tcp::endpoint endpoint;
	clock_t::time_point startup_deadline;
};

struct config {
	static config parse(const po::variables_map& vars) {
		boost::system::error_code err;
		auto addr = ip::make_address_v4(vars["addr"].as<std::string>(), err);
		if (err) {
			throw std::invalid_argument("invalid IPv4 address");
		}

		auto cpus = vars["cpus"].as<std::vector<uint16_t>>();
		if (cpus.empty()) {
			throw std::invalid_argument("at least one worker CPU is required");
		}

		auto clients_count = vars["clients-count"].as<size_t>();
		if (clients_count == 0) {
			throw std::invalid_argument("at least one client is required");
		}

		auto send_payload = vars["send-payload"].as<size_t>();
		if (send_payload < sizeof(timestamp_t)) {
			throw std::invalid_argument("send-payload must fit the timestamp");
		}

		const auto send_rate = vars["send-rate"].as<double>();
		if (!std::isfinite(send_rate) || send_rate < 0.0) {
			throw std::invalid_argument("send-rate must be finite and nonnegative");
		}

		const auto batch_size = vars["batch-size"].as<size_t>();
		if (batch_size == 0 || batch_size > send_queue::capacity) {
			throw std::invalid_argument("batch-size must fit the send queue");
		}

		const auto startup_window = milliseconds_t{vars["startup-window"].as<milliseconds_t::rep>()};
		if (startup_window <= milliseconds_t::zero()) {
			throw std::invalid_argument("startup-window must be positive");
		}

		return config{
			.send_count     = vars["send-count"].as<size_t>(),
			.send_payload   = send_payload,
			.batch_size     = batch_size,
			.send_rate      = send_rate,
			.clients_count  = clients_count,
			.addr           = addr,
			.port           = vars["port"].as<uint16_t>(),
			.startup_window = startup_window,
			.cpus           = std::move(cpus),
		};
	}

	std::vector<worker_config> split() const {
		if (send_count == 0) {
			return {};
		}

		const auto worker_count = cpus.size();

		auto clients_per_worker = clients_count / worker_count;
		auto extra_clients      = clients_count % worker_count;
		auto sends_per_client   = send_count / clients_count;
		auto extra_sends        = send_count % clients_count;
		const auto now = clock_t::now();
		if (startup_window > std::chrono::duration_cast<milliseconds_t>(clock_t::time_point::max() - now)) {
			throw std::invalid_argument("startup-window is too large");
		}
		const auto startup_deadline = now + startup_window;

		std::vector<worker_config> worker_configs;
		worker_configs.reserve(worker_count);
		for (size_t i = 0; i < worker_count; ++i) {
			const auto clients = clients_per_worker + (i < extra_clients);
			const auto worker_extra_sends = std::min(clients, extra_sends);
			extra_sends -= worker_extra_sends;
			const auto sends = clients * sends_per_client + worker_extra_sends;
			if (sends == 0) {
				continue;
			}

			worker_configs.push_back(worker_config{
				.cpu              = cpus[i],
				.send_count       = sends,
				.send_payload     = send_payload,
				.batch_size       = batch_size,
				.send_rate        = send_rate * (static_cast<double>(sends) / static_cast<double>(send_count)),
				.clients_count    = clients,
				.endpoint         = {addr, port},
				.startup_deadline = startup_deadline,
			});
		}
		return worker_configs;
	}

	size_t send_count;
	size_t send_payload;
	size_t batch_size;
	double send_rate;
	size_t clients_count;
	ip::address_v4 addr;
	uint16_t port;
	milliseconds_t startup_window;
	std::vector<uint16_t> cpus;
};

} // namespace benchmark
