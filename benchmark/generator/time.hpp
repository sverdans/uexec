#pragma once

#include <chrono>
#include <cstdint>
#include <stdexcept>

namespace benchmark {

using clock_t        = std::chrono::steady_clock;
using timestamp_t    = std::int64_t;
using duration_t     = clock_t::duration;
using milliseconds_t = std::chrono::milliseconds;

constexpr std::chrono::nanoseconds as_ns(duration_t value) noexcept {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(value);
}

constexpr timestamp_t to_timestamp(clock_t::time_point time) noexcept {
	return as_ns(time.time_since_epoch()).count();
}

constexpr duration_t elapsed_latency(timestamp_t sent_at, timestamp_t received_at) noexcept {
	return std::chrono::duration_cast<duration_t>(std::chrono::nanoseconds{received_at - sent_at});
}

inline duration_t send_interval(double rate) {
	if (rate == 0.0) {
		return duration_t::zero();
	}
	const auto seconds = std::chrono::duration<double>{1.0 / rate};
	if (seconds > std::chrono::hours{24}) {
		throw std::invalid_argument("worker send interval exceeds 24 hours");
	}
	return std::chrono::ceil<duration_t>(seconds);
}

} // namespace benchmark
