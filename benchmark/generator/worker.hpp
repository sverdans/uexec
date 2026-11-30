#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <stop_token>
#include <utility>
#include <vector>

#include <generator/buffer.hpp>
#include <generator/client.hpp>
#include <generator/config.hpp>
#include <generator/result.hpp>
#include <generator/send_queue.hpp>
#include <generator/time.hpp>
#include <generator/worker_context.hpp>

namespace benchmark {

class worker final {
	static constexpr size_t send_budget = send_queue::capacity;
	static constexpr size_t pool_size = 32 * 1024 * 1024;

public:
	explicit worker(worker_config cfg)
		: _pool(pool_size / cfg.send_payload, cfg.send_payload)
		, _context(std::move(cfg)) {
		const auto clients_count = _context.cfg.clients_count;
		_clients.reserve(clients_count);
		for (size_t i = 0; i < clients_count; ++i) {
			_clients.emplace_back(_context);
		}
	}

public:
	worker_result run(std::stop_token token) {
		const std::stop_callback stop(token, [this] { _context.io.stop(); });

		for (auto& client : _clients) {
			client.start();
		}

		wait_startup_deadline();

		size_t queued = 0;
		while (not should_stop()) {
			const auto timestamp = clock_t::now();
			const auto need_send = std::min(frames_due(timestamp, queued), send_budget);
			if (need_send != 0) {
				const auto can_send = std::min(need_send, _pool.available());
				_context.result.metrics.buffer_starvation += need_send - can_send;
				queued += queue_frames(can_send);
			}
			_context.io.poll();
		}

		_context.result.metrics.missed = _context.cfg.send_count - _context.result.latencies.size();
		return std::move(_context.result);
	}

private:
	bool should_stop() const noexcept {
		return _context.io.stopped() || _context.result.latencies.size() >= _context.cfg.send_count;
	}

	void wait_startup_deadline() {
		while (not _context.io.stopped() && clock_t::now() < _context.cfg.startup_deadline) {
			_context.io.poll();
		}
	}

	size_t queue_frames(size_t count) {
		std::array<client*, send_budget> ready;
		size_t ready_count = 0;
		const auto batch_size = _context.cfg.batch_size;
		size_t queued = 0;
		size_t skipped = 0;
		while (queued < count && skipped < _clients.size()) {
			auto& client = _clients[_next_client];
			_next_client = (_next_client + 1) % _clients.size();
			if (not client.can_send()) {
				_context.result.metrics.full_queue_skips += client.queue_full();
				++skipped;
				continue;
			}
			skipped = 0;

			const auto batch = std::min(batch_size, count - queued);
			for (size_t i = 0; i < batch && client.can_send(); ++i) {
				if (client.send(_pool.alloc())) {
					ready[ready_count++] = &client;
				}
				++queued;
			}
		}

		for (size_t i = 0; i < ready_count; ++i) {
			ready[i]->flush();
		}
		return queued;
	}

	size_t frames_due(clock_t::time_point now, size_t queued) const noexcept {
		const auto& cfg = _context.cfg;
		if (now < cfg.startup_deadline || queued >= cfg.send_count) {
			return 0;
		}
		if (cfg.send_rate == 0.0) {
			return cfg.send_count - queued;
		}

		const auto elapsed = std::chrono::duration<double>(now - cfg.startup_deadline);
		const auto intervals = elapsed.count() * cfg.send_rate;
		if (intervals >= static_cast<double>(cfg.send_count - 1)) {
			return cfg.send_count - queued;
		}

		// The first frame is due at the startup deadline itself.
		const auto scheduled = static_cast<size_t>(intervals) + 1;
		return scheduled > queued ? scheduled - queued : 0;
	}

private:
	buffer_pool _pool;
	worker_context _context;
	std::vector<client> _clients;
	size_t _next_client = 0;
};

} // namespace benchmark
