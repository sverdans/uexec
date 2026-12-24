#include <concepts>

#include <uexec/detail/meta.hpp>

namespace {

using uexec::detail::concat_signatures_t;
using uexec::detail::remove_signatures_t;

using ex::completion_signatures;
using ex::set_error_t;
using ex::set_stopped_t;
using ex::set_value_t;

using empty_signature = completion_signatures<>;

#define TEST_SAME_AS(name, ...) static_assert(std::same_as<__VA_ARGS__>, #name)

TEST_SAME_AS(RemoveSignatures.EmptyInput,
	remove_signatures_t<set_value_t, empty_signature>,
	empty_signature
);

TEST_SAME_AS(RemoveSignatures.MissingTagPreservesArguments,
	remove_signatures_t<set_error_t, completion_signatures<set_value_t(int&, const double&)>>,
	completion_signatures<set_value_t(int&, const double&)>
);

TEST_SAME_AS(RemoveSignatures.RemovesOnlySignature,
	remove_signatures_t<set_stopped_t, completion_signatures<set_stopped_t()>>,
	empty_signature
);

TEST_SAME_AS(RemoveSignatures.RemovesAllMatchingValues,
	remove_signatures_t<set_value_t, completion_signatures<set_value_t(), set_error_t(int), set_value_t(int)>>,
	completion_signatures<set_error_t(int)>
);

TEST_SAME_AS(RemoveSignatures.PreservesRemainingOrder,
	remove_signatures_t<set_error_t, completion_signatures<set_value_t(), set_error_t(int), set_stopped_t()>>,
	completion_signatures<set_value_t(), set_stopped_t()>
);

TEST_SAME_AS(ConcatSignatures.NoInputs,
	concat_signatures_t<>,
	empty_signature
);

TEST_SAME_AS(ConcatSignatures.DeduplicatesWithinInput,
	concat_signatures_t<completion_signatures<set_stopped_t(), set_stopped_t()>>,
	completion_signatures<set_stopped_t()>
);

TEST_SAME_AS(ConcatSignatures.SkipsEmptyInputAndPreservesReferences,
	concat_signatures_t<
		completion_signatures<set_value_t(int&)>,
		empty_signature,
		completion_signatures<set_value_t(int)>
	>,
	completion_signatures<set_value_t(int&), set_value_t(int)>
);

TEST_SAME_AS(ConcatSignatures.KeepsFirstOccurrenceAcrossInputs,
	concat_signatures_t<
		completion_signatures<set_error_t(int)>,
		completion_signatures<set_stopped_t(), set_error_t(int)>
	>,
	completion_signatures<set_error_t(int), set_stopped_t()>
);

#undef TEST_SAME_AS

} // namespace
