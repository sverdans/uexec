#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <print>
#include <utility>
#include <vector>

#include <generator/latencies.hpp>
#include <generator/time.hpp>

namespace benchmark {

namespace fs = std::filesystem;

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

	void dump_json(const fs::path& path) const {
		std::ofstream report;
		report.exceptions(std::ios::failbit | std::ios::badbit);
		report.open(path);
		std::println(report,
			"{{\n"
			"  \"metrics\": {{\n"
			"    \"received\":          {},\n"
			"    \"missed\":            {},\n"
			"    \"buffer_starvation\": {},\n"
			"    \"full_queue_skips\":  {},\n"
			"    \"actual_rate\":       {}\n"
			"  }},\n"
			"  \"latency_ns\": {{\n"
			"    \"min\":      {},\n"
			"    \"max\":      {},\n"
			"    \"p50\":      {},\n"
			"    \"p90\":      {},\n"
			"    \"p95\":      {},\n"
			"    \"p99\":      {},\n"
			"    \"p99.9\":    {},\n"
			"    \"p99.99\":   {},\n"
			"    \"p99.999\":  {},\n"
			"    \"p99.9999\": {}\n"
			"  }}\n"
			"}}",
			_latencies.size(),
			_metrics.missed,
			_metrics.buffer_starvation,
			_metrics.full_queue_skips,
			actual_rate(),
			as_ns(_latencies.min()).count(),
			as_ns(_latencies.max()).count(),
			as_ns(_latencies.get_percentile<p50>()).count(),
			as_ns(_latencies.get_percentile<p90>()).count(),
			as_ns(_latencies.get_percentile<p95>()).count(),
			as_ns(_latencies.get_percentile<p99>()).count(),
			as_ns(_latencies.get_percentile<p99_9>()).count(),
			as_ns(_latencies.get_percentile<p99_99>()).count(),
			as_ns(_latencies.get_percentile<p99_999>()).count(),
			as_ns(_latencies.get_percentile<p99_9999>()).count());
		report.close();
	}

private:
	benchmark::metrics _metrics;
	latencies _latencies;
	duration_t _elapsed;
};

} // namespace benchmark
