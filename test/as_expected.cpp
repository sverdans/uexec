#include <expected>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include <execution.hpp>

#include <gtest/gtest.h>

#include <uexec/as_expected.hpp>

namespace {

enum class completion_kind { value, error, stopped };

enum class test_error { failed };

enum class alternate_error { failed };

struct alternate_env_query {};

struct alternate_env {
	void query(alternate_env_query) const noexcept {}
};

template <completion_kind Kind, typename Value = void>
struct test_sender {
	using sender_concept = ex::sender_tag;

	struct void_value {};

	using stored_value_t = std::conditional_t<std::is_void_v<Value>, void_value, Value>;

	template <typename Env>
	using error_t = std::conditional_t<
		requires(const Env& env) { env.query(alternate_env_query{}); },
		alternate_error,
		test_error
	>;

	template <typename Self, typename Env>
	static consteval auto get_completion_signatures() noexcept {
		using error_signature_t = ex::set_error_t(error_t<Env>);
		if constexpr (std::is_void_v<Value>) {
			return ex::completion_signatures<ex::set_stopped_t(), error_signature_t, ex::set_value_t()>{};
		} else {
			return ex::completion_signatures<ex::set_stopped_t(), error_signature_t, ex::set_value_t(Value)>{};
		}
	}

	template <typename Receiver>
	struct operation {
		using operation_state_concept = ex::operation_state_tag;

		void start() & noexcept {
			if constexpr (Kind == completion_kind::error) {
				ex::set_error(std::move(rcvr), error_t<ex::env_of_t<Receiver>>::failed);
			} else if constexpr (Kind == completion_kind::stopped) {
				ex::set_stopped(std::move(rcvr));
			} else if constexpr (std::is_void_v<Value>) {
				ex::set_value(std::move(rcvr));
			} else {
				ex::set_value(std::move(rcvr), std::move(value));
			}
		}

		Receiver rcvr;
		[[no_unique_address]] stored_value_t value;
	};

	template <typename Receiver>
	auto connect(Receiver rcvr) && noexcept {
		return operation<Receiver>{std::move(rcvr), std::move(value)};
	}

	[[no_unique_address]] stored_value_t value{};
};

template <completion_kind Kind, typename Value>
auto make_test_sender(Value&& value) {
	return test_sender<Kind, std::remove_cvref_t<Value>>{std::forward<Value>(value)};
}

template <completion_kind Kind>
auto make_test_sender() {
	return test_sender<Kind, void>{};
}

TEST(AsExpected, WrapsValue) {
	auto sndr = make_test_sender<completion_kind::value>(67);
	auto res = ex::sync_wait(uexec::as_expected(sndr));
	ASSERT_TRUE(res.has_value());
	const auto& [result] = *res;
	ASSERT_TRUE(result.has_value());
	ASSERT_EQ(*result, 67);
}

TEST(AsExpected, WrapsVoid) {
	auto res = ex::sync_wait(uexec::as_expected(make_test_sender<completion_kind::value>()));
	ASSERT_TRUE(res.has_value());
	const auto& [result] = *res;
	static_assert(std::is_same_v<std::remove_cvref_t<decltype(result)>, std::expected<void, test_error>>);
	ASSERT_TRUE(result.has_value());
}

TEST(AsExpected, WrapsError) {
	auto res = ex::sync_wait(uexec::as_expected(make_test_sender<completion_kind::error>(0)));
	ASSERT_TRUE(res.has_value());
	const auto& [result] = *res;
	ASSERT_FALSE(result.has_value());
	ASSERT_EQ(result.error(), test_error::failed);
}

TEST(AsExpected, WrapsErrorInAlternateEnv) {
	auto sndr = uexec::as_expected(make_test_sender<completion_kind::error>(0));
	auto res = ex::sync_wait(ex::write_env(std::move(sndr), alternate_env{}));
	ASSERT_TRUE(res.has_value());
	const auto& [result] = *res;
	static_assert(std::is_same_v<std::remove_cvref_t<decltype(result)>, std::expected<int, alternate_error>>);
	ASSERT_FALSE(result.has_value());
	ASSERT_EQ(result.error(), alternate_error::failed);
}

TEST(AsExpected, ForwardsStopped) {
	auto res = ex::sync_wait(uexec::as_expected(make_test_sender<completion_kind::stopped>()));
	ASSERT_FALSE(res.has_value());
}

} // namespace
