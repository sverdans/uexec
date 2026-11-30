#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <utility>
#include <vector>

#include <generator/latencies.hpp>
#include <generator/time.hpp>

namespace benchmark {

struct metrics {
	size_t buffer_starvation = 0;
	size_t full_queue_skips = 0;
	size_t missed = 0;

	metrics& operator+=(const metrics& other) noexcept {
		buffer_starvation += other.buffer_starvation;
		full_queue_skips  += other.full_queue_skips;
		missed            += other.missed;
		return *this;
	}
};

struct worker_result {
	benchmark::metrics metrics;
	std::vector<duration_t> latencies;
	duration_t elapsed{};
};

class benchmark_result final {
private:
	explicit benchmark_result(worker_result result)
		: _metrics(result.metrics)
		, _latencies(std::move(result.latencies))
		, _elapsed(result.elapsed) {}

public:
	static benchmark_result merge(std::vector<worker_result> parts) {
		if (parts.size() == 1) {
			return benchmark_result(std::move(parts.front()));
		}

		worker_result result;
		size_t count = 0;
		for (const auto& part : parts) {
			result.metrics += part.metrics;
			result.elapsed = std::max(result.elapsed, part.elapsed);
			count += part.latencies.size();
		}

		result.latencies.reserve(count);
		for (const auto& part : parts) {
			result.latencies.insert(result.latencies.end(), part.latencies.begin(), part.latencies.end());
		}
		return benchmark_result(std::move(result));
	}

public:
	const benchmark::metrics& metrics() const noexcept { return _metrics; }

	const latencies& samples() const noexcept { return _latencies; }

	double actual_rate() const noexcept {
		const auto seconds = std::chrono::duration<double>(_elapsed).count();
		return seconds > 0.0 ? static_cast<double>(_latencies.size()) / seconds : 0.0;
	}

private:
	benchmark::metrics _metrics;
	latencies _latencies;
	duration_t _elapsed;
};

} // namespace benchmark
