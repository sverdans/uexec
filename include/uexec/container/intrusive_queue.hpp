#pragma once

#include <concepts>
#include <utility>

#include <uexec/container/concept.hpp>

namespace uexec {

template <typename M, typename T>
concept next_member = member_of<M, T> && requires(T& object, M field) {
	{ object.*field } -> std::same_as<T*&>;
};

template <typename T, next_member<T> auto next_field>
class intrusive_queue {
	static T*& next(T* node) noexcept { return node->*next_field; }

public:
	constexpr intrusive_queue() noexcept = default;

	intrusive_queue(const intrusive_queue&) = delete;

	intrusive_queue& operator=(const intrusive_queue&) = delete;

	intrusive_queue(intrusive_queue&& other) noexcept
		: _head(std::exchange(other._head, nullptr))
		, _tail(std::exchange(other._tail, nullptr)) {}

	intrusive_queue& operator=(intrusive_queue&& other) noexcept {
		std::swap(_head, other._head);
		std::swap(_tail, other._tail);
		return *this;
	}

public:
	bool empty() const noexcept { return _head == nullptr; }

	T* front() noexcept { return _head; }

	void push(T* node) noexcept {
		next(node) = nullptr;
		if (empty()) {
			_head = node;
		} else {
			next(_tail) = node;
		}
		_tail = node;
	}

	void pop() noexcept { _head = next(_head); }

	bool erase(T* node) noexcept {
		T* prev = nullptr;
		for (auto* curr = _head; curr; curr = next(curr)) {
			if (curr == node) {
				unlink(prev, curr);
				return true;
			}
			prev = curr;
		}
		return false;
	}

private:
	void unlink(T* prev, T* node) noexcept {
		if (prev) {
			next(prev) = next(node);
		} else {
			_head = next(node);
		}
		if (node == _tail) {
			_tail = prev;
		}
		next(node) = nullptr;
	}

private:
	T* _head = nullptr;
	T* _tail = nullptr;
};

} // namespace uexec
