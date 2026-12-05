#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <generator/time.hpp>

namespace benchmark {

template <size_t Numerator, size_t Denominator>
struct percentile {
	static_assert(Numerator > 0 && Numerator <= Denominator);
	static constexpr size_t numerator = Numerator;
	static constexpr size_t denominator = Denominator;
};

using p50      = percentile<     50,       100>;
using p90      = percentile<     90,       100>;
using p95      = percentile<     95,       100>;
using p99      = percentile<     99,       100>;
using p99_9    = percentile<    999,     1'000>;
using p99_99   = percentile<  9'999,    10'000>;
using p99_999  = percentile< 99'999,   100'000>;
using p99_9999 = percentile<999'999, 1'000'000>;

class latencies final {
public:
	explicit latencies(std::vector<duration_t> samples)
		: _samples(std::move(samples)) {
		if (_samples.empty()) {
			throw std::runtime_error("benchmark result has no latency samples");
		}
		std::sort(_samples.begin(), _samples.end());
	}

public:
	size_t size() const noexcept { return _samples.size(); }

	duration_t min() const noexcept { return _samples.front(); }

	duration_t max() const noexcept { return _samples.back(); }

	template <class Percentile>
	duration_t get_percentile() const noexcept {
		const auto scaled = static_cast<__uint128_t>(size()) * Percentile::numerator;
		const auto rank   = (scaled + Percentile::denominator - 1) / Percentile::denominator;
		return _samples[static_cast<size_t>(rank) - 1];
	}

private:
	std::vector<duration_t> _samples;
};

} // namespace benchmark
