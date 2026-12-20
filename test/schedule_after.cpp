#include <array>
#include <chrono>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <execution.hpp>

#include <uexec/io_context.hpp>
#include <uexec/schedule_after.hpp>

namespace {

using namespace uexec;
using namespace std::chrono_literals;

TEST(ScheduleAfter, MeasuresDelayFromStart) {
	io_context ctx{64};

	auto timer = schedule_after(ctx, 2ms);
	std::this_thread::sleep_for(2ms);

	time_point started = steady_clock::now();
	time_point completed;

	ctx.spawn(
		std::move(timer) |
		ex::then([&] noexcept {
			completed = steady_clock::now();
			ctx.request_stop();
		})
	);
	ctx.run_until_stopped();
	ASSERT_GE(completed, started + 2ms);
}

TEST(ScheduleAfter, CompletesImmediatelyWithNonPositiveDelay) {
	io_context ctx{64};
	int completed = 0;
	int cancelled = 0;

	for (auto delay : {-1ms, 0ms}) {
		ctx.spawn(
			schedule_after(delay) |
			ex::then([&] noexcept {
				if (++completed == 2) {
					ctx.request_stop();
				}
			})
		);
	}

	ctx.spawn(
		schedule_after(10ms) |
		ex::then([&ctx] noexcept {
			ctx.request_stop();
		}) |
		ex::upon_stopped([&] noexcept {
			++cancelled;
		})
	);

	ctx.run_until_stopped();

	ASSERT_EQ(completed, 2);
	ASSERT_EQ(cancelled, 1);
}

TEST(ScheduleAfter, CompletesInDeadlineOrder) {
	io_context ctx{64};
	using pair = std::pair<duration, int>;
	constexpr auto order = std::to_array<pair>({{10ms, 2}, {2ms, 0}, {5ms, 1}});
	std::vector<int> keys;

	for (auto [delay, key] : order) {
		ctx.spawn(
			schedule_after(delay) |
			ex::then([&, key] noexcept {
				keys.push_back(key);
				if (keys.size() == order.size()) {
					ctx.request_stop();
				}
			})
		);
	}
	ctx.run_until_stopped();
	ASSERT_EQ(keys, (std::vector<int>{0, 1, 2}));
}

TEST(ScheduleAfter, ContextStopCancelsPendingTimer) {
	io_context ctx{64};
	bool stopped = false;
	ctx.spawn(
		schedule_after(10ms) |
		ex::upon_stopped([&stopped] noexcept { stopped = true; })
	);
	ctx.spawn(
		schedule_after(2ms) |
		ex::then([&ctx] noexcept { ctx.request_stop(); })
	);
	ctx.run_until_stopped();
	ASSERT_TRUE(stopped);
}

} // namespace
