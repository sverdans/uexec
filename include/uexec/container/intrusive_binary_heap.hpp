#pragma once

#include <concepts>
#include <cstddef>
#include <vector>

#include <uexec/container/concept.hpp>

namespace uexec {

template <typename M, typename T>
concept index_member = member_of<M, T> && requires(T& object, M field) {
	{ object.*field } -> std::same_as<size_t&>;
};

template <typename M, typename T>
concept value_member = member_of<M, T> && requires(T& lhs, T& rhs, M field) {
	{ static_cast<bool>(lhs.*field < rhs.*field) };
};

template <typename T, value_member<T> auto key, index_member<T> auto index>
class intrusive_binary_heap {
	static bool less(T* lhs, T* rhs) noexcept { return static_cast<bool>(lhs->*key < rhs->*key); }

	static size_t parent_index(size_t position) noexcept { return (position - 1) / 2; }

public:
	intrusive_binary_heap() = default;

	explicit intrusive_binary_heap(size_t capacity) { _nodes.reserve(capacity); }

	intrusive_binary_heap(const intrusive_binary_heap&) = delete;

	intrusive_binary_heap& operator=(const intrusive_binary_heap&) = delete;

	intrusive_binary_heap(intrusive_binary_heap&&) = default;

	intrusive_binary_heap& operator=(intrusive_binary_heap&&) = default;

public:
	bool empty() const noexcept { return _nodes.empty(); }

	T* front() noexcept { return _nodes[0]; }

	void insert(T* node) {
		_nodes.push_back(node);
		sift_up(_nodes.size() - 1, node);
	}

	void pop() noexcept { erase(front()); }

	void erase(T* node) noexcept {
		auto position = node->*index;
		auto last = _nodes.back();
		_nodes.pop_back();
		if (last == node) {
			return;
		}

		if (position != 0 && less(last, _nodes[parent_index(position)])) {
			sift_up(position, last);
		} else {
			sift_down(position, last);
		}
	}

private:
	void place(size_t position, T* node) noexcept {
		_nodes[position] = node;
		node->*index = position;
	}

	void sift_up(size_t position, T* node) noexcept {
		while (position != 0) {
			auto parent = parent_index(position);
			if (!less(node, _nodes[parent])) {
				break;
			}
			place(position, _nodes[parent]);
			position = parent;
		}
		place(position, node);
	}

	void sift_down(size_t position, T* node) noexcept {
		while (position < _nodes.size() / 2) {
			auto child = position * 2 + 1;
			auto right = child + 1;
			if (right < _nodes.size() && less(_nodes[right], _nodes[child])) {
				child = right;
			}
			if (!less(_nodes[child], node)) {
				break;
			}
			place(position, _nodes[child]);
			position = child;
		}
		place(position, node);
	}

private:
	std::vector<T*> _nodes;
};

} // namespace uexec
