#pragma once

#include <concepts>
#include <type_traits>

namespace uexec {

template <typename Compare, typename T>
concept nothrow_comparator =
	std::is_nothrow_default_constructible_v<Compare> &&
	std::is_nothrow_move_constructible_v<Compare> &&
	std::is_nothrow_move_assignable_v<Compare> &&
	std::strict_weak_order<const Compare&, const T&, const T&> &&
	std::is_nothrow_invocable_r_v<bool, const Compare&, const T&, const T&>;

} // namespace uexec
