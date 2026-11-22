#pragma once

#include <cassert>
#include <concepts>
#include <memory>
#include <utility>

namespace uexec {
namespace detail {

template <typename T>
concept intrusive = requires(T* node) {
	{ *(node->next) } -> std::same_as<T&>;
};

template <intrusive Node>
class intrusive_queue {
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

	void pop() noexcept { _head = _head->next; }

	Node* front() noexcept { return _head; }

	void push(Node* node) noexcept {
		node->next = nullptr;
		if (empty()) {
			_head = node;
			_tail = _head;
		} else {
			_tail->next = node;
			_tail = _tail->next;
		}
	}

	bool erase(Node* node) noexcept {
		Node* prev = nullptr;
		for (Node* curr = _head; curr; curr = curr->next) {
			if (curr != node) {
				prev = curr;
				continue;
			}

			if (prev) {
				prev->next = curr->next;
			} else {
				_head = curr->next;
			}

			if (curr == _tail) {
				_tail = prev;
			}
			return true;
		}

		return false;
	}

private:
	Node* _head = nullptr;
	Node* _tail = nullptr;
};

} // namespace detail
} // namespace uexec
