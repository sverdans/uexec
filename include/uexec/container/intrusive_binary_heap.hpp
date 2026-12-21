#pragma once

#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#include <uexec/container/nothrow_comparator.hpp>

namespace uexec {

template <typename T, size_t T::* index_field, nothrow_comparator<T> Compare = std::less<>>
class intrusive_binary_heap {
	static size_t& index(T* node) noexcept { return node->*index_field; }

	static size_t parent_index(size_t position) noexcept { return (position - 1) / 2; }

public:
	intrusive_binary_heap() noexcept = default;

	explicit intrusive_binary_heap(Compare compare) noexcept
		: _compare(std::move(compare)) {}

	explicit intrusive_binary_heap(size_t capacity, Compare compare = {})
		: _compare(std::move(compare)) { _nodes.reserve(capacity); }

	intrusive_binary_heap(const intrusive_binary_heap&) = delete;

	intrusive_binary_heap& operator=(const intrusive_binary_heap&) = delete;

	intrusive_binary_heap(intrusive_binary_heap&& other) noexcept
		: _nodes(std::move(other._nodes))
		, _compare(std::exchange(other._compare, Compare{})) {}

	intrusive_binary_heap& operator=(intrusive_binary_heap&& other) noexcept {
		if (this != &other) [[likely]] {
			std::swap(_nodes, other._nodes);
			std::swap(_compare, other._compare);
		}
		return *this;
	}

public:
	bool empty() const noexcept { return _nodes.empty(); }

	T* front() const noexcept { return empty() ? nullptr : _nodes.front(); }

	void insert(T* node) {
		_nodes.push_back(node);
		sift_up(_nodes.size() - 1, node);
	}

	void pop() noexcept { erase(front()); }

	void erase(T* node) noexcept {
		auto position = index(node);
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
	bool less(const T* lhs, const T* rhs) const noexcept {
		return std::invoke(_compare, *lhs, *rhs);
	}

	void place(size_t position, T* node) noexcept {
		_nodes[position] = node;
		index(node) = position;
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
	[[no_unique_address]] Compare _compare;
};

} // namespace uexec
