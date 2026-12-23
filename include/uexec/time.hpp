#pragma once

#include <chrono>

#include <linux/time_types.h>

namespace uexec {

using steady_clock = std::chrono::steady_clock;
using duration     = steady_clock::duration;
using time_point   = steady_clock::time_point;

namespace detail {

constexpr __kernel_timespec to_kernel_timespec(duration interval) noexcept {
	using namespace std::chrono;
	auto sec  = floor<seconds>(interval);
	auto nsec = duration_cast<nanoseconds>(interval - sec);
	return {
		.tv_sec  = sec.count(),
		.tv_nsec = nsec.count(),
	};
}

constexpr time_point time_after(time_point point, duration interval) noexcept {
	if (interval <= duration::zero()) [[unlikely]] {
		return point;
	}

	if (point > time_point::max() - interval) [[unlikely]] {
		return time_point::max();
	}

	return point + interval;
}

} // namespace detail
} // namespace uexec
