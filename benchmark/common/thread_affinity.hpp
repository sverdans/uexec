#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <system_error>

#include <pthread.h>
#include <sched.h>

namespace benchmark {

inline void set_thread_affinity(uint16_t cpu) {
	if (cpu >= CPU_SETSIZE) {
		throw std::invalid_argument("CPU index exceeds the affinity mask");
	}

	cpu_set_t mask;
	CPU_ZERO(&mask);
	CPU_SET(static_cast<std::size_t>(cpu), &mask);
	const int res = pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask);
	if (res != 0) {
		throw std::system_error(res, std::generic_category(), "pthread_setaffinity_np");
	}
}

} // namespace benchmark
