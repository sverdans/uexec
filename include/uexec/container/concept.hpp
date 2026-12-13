#pragma once

namespace uexec {

template <typename M, typename T>
concept member_of = requires(T& object, M field) {
	object.*field;
};

} // namespace uexec
