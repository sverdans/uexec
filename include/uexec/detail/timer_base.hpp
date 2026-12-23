#pragma once

#include <uexec/time.hpp>
#include <uexec/container/intrusive_rb_tree.hpp>

namespace uexec {
namespace detail {

struct timer_base {
	virtual void complete() noexcept = 0;

	rb_tree_hook<timer_base> rb_hook;
	time_point deadline;
};

struct timer_less {
	bool operator()(const timer_base& lhs, const timer_base& rhs) const noexcept {
		return lhs.deadline < rhs.deadline;
	}
};

// Сознательно отказались от indexed_binary_heap в пользу intrusive_rb_tree.
// При расширении массива указателей indexed_binary_heap может выбросить std::bad_alloc.
// В таком случае пришлось бы либо передать обработку ошибки пользователю, либо допустить std::terminate.
// intrusive_rb_tree гарантирует noexcept для insert(), что позволяет сохранить
// сигнатуры завершения timer sender ограниченными set_value() и set_stopped().
using timer_queue = intrusive_rb_tree<timer_base, &timer_base::rb_hook, timer_less>;

} // namespace detail
} // namespace uexec
