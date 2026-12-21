#pragma once

#include <functional>
#include <utility>

#include <uexec/container/nothrow_comparator.hpp>

namespace uexec {

enum class rb_color { red, black };

template <typename T>
struct rb_tree_hook {
	T* left = nullptr;
	T* right = nullptr;
	T* parent = nullptr;
	rb_color color = rb_color::red;
};

template <typename T, rb_tree_hook<T> T::* hook_field, nothrow_comparator<T> Compare = std::less<>>
class intrusive_rb_tree {
	static rb_tree_hook<T>& hook(T* node) noexcept { return node->*hook_field; }

	static T*& left(T* node) noexcept { return hook(node).left; }

	static T*& right(T* node) noexcept { return hook(node).right; }

	static T*& parent(T* node) noexcept { return hook(node).parent; }

	static rb_color& color(T* node) noexcept { return hook(node).color; }

	static bool is_red(T* node) noexcept { return node && color(node) == rb_color::red; }

public:
	intrusive_rb_tree() noexcept = default;

	explicit intrusive_rb_tree(Compare compare) noexcept : _compare(std::move(compare)) {}

	intrusive_rb_tree(const intrusive_rb_tree&) = delete;

	intrusive_rb_tree& operator=(const intrusive_rb_tree&) = delete;

	intrusive_rb_tree(intrusive_rb_tree&& other) noexcept
		: _root(std::exchange(other._root, nullptr))
		, _min(std::exchange(other._min, nullptr))
		, _max(std::exchange(other._max, nullptr))
		, _compare(std::exchange(other._compare, Compare{})) {}

	intrusive_rb_tree& operator=(intrusive_rb_tree&& other) noexcept {
		if (this != &other) [[likely]] {
			std::swap(_root, other._root);
			std::swap(_min, other._min);
			std::swap(_max, other._max);
			std::swap(_compare, other._compare);
		}
		return *this;
	}

public:
	bool empty() const noexcept { return _root == nullptr; }

	T* front() const noexcept { return _min; }

	T* back() const noexcept { return _max; }

	void insert(T* node) noexcept {
		T* parent_node = nullptr;
		T** link = &_root;
		if (not _max) {
			_min = _max = node;
		} else if (not less(node, _max)) {
			parent_node = _max;
			link = &right(parent_node);
			_max = node;
		} else {
			while (*link) {
				parent_node = *link;
				link = less(node, parent_node) ? &left(parent_node) : &right(parent_node);
			}
			if (link == &left(_min)) {
				_min = node;
			}
		}

		hook(node) = {.parent = parent_node};
		*link = node;
		fix_insert(node);
	}

	void pop() noexcept { erase(front()); }

	void erase(T* node) noexcept {
		if (node == _min) {
			_min = right(node) ? right(node) : parent(node);
		}
		if (node == _max) {
			_max = left(node) ? left(node) : parent(node);
		}

		T* parent_node = parent(node);
		T* child = nullptr;
		auto removed_color = color(node);
		if (not left(node) || not right(node)) {
			child = left(node) ? left(node) : right(node);
			replace(node, child);
		} else {
			auto* successor = right(node);
			while (left(successor)) {
				successor = left(successor);
			}
			removed_color = color(successor);
			child = right(successor);
			if (parent(successor) == node) {
				parent_node = successor;
			} else {
				parent_node = parent(successor);
				replace(successor, child);
				right(successor) = right(node);
				parent(right(successor)) = successor;
			}
			replace(node, successor);
			left(successor) = left(node);
			parent(left(successor)) = successor;
			color(successor) = color(node);
		}

		hook(node) = {};
		if (removed_color == rb_color::black) {
			fix_erase(child, parent_node);
		}
	}

private:
	bool less(const T* lhs, const T* rhs) const noexcept {
		return std::invoke(_compare, *lhs, *rhs);
	}

	void replace(T* node, T* replacement) noexcept {
		auto* parent_node = parent(node);
		if (not parent_node) {
			_root = replacement;
		} else if (node == left(parent_node)) {
			left(parent_node) = replacement;
		} else {
			right(parent_node) = replacement;
		}
		if (replacement) {
			parent(replacement) = parent_node;
		}
	}

	void rotate_up(T* child) noexcept {
		auto* parent_node = parent(child);
		bool is_left = child == left(parent_node);
		auto& inner = is_left ? right(child) : left(child);
		auto& link = is_left ? left(parent_node) : right(parent_node);
		replace(parent_node, child);
		link = inner;
		if (inner) {
			parent(inner) = parent_node;
		}
		inner = parent_node;
		parent(parent_node) = child;
	}

	void fix_insert(T* node) noexcept {
		while (is_red(parent(node))) {
			auto* parent_node = parent(node);
			auto* grandparent = parent(parent_node);
			bool is_left = parent_node == left(grandparent);
			auto* uncle = is_left ? right(grandparent) : left(grandparent);
			if (is_red(uncle)) {
				color(parent_node) = rb_color::black;
				color(uncle) = rb_color::black;
				color(grandparent) = rb_color::red;
				node = grandparent;
				continue;
			}

			if (is_left != (node == left(parent_node))) {
				rotate_up(node);
				parent_node = node;
			}
			color(parent_node) = rb_color::black;
			color(grandparent) = rb_color::red;
			rotate_up(parent_node);
			break;
		}
		color(_root) = rb_color::black;
	}

	void fix_erase(T* node, T* parent_node) noexcept {
		while (node != _root && not is_red(node)) {
			bool is_left = node == left(parent_node);
			auto& sibling = is_left ? right(parent_node) : left(parent_node);
			if (is_red(sibling)) {
				color(sibling) = rb_color::black;
				color(parent_node) = rb_color::red;
				rotate_up(sibling);
			}

			auto* near_child = is_left ? left(sibling) : right(sibling);
			auto* far_child = is_left ? right(sibling) : left(sibling);
			if (not is_red(far_child)) {
				if (not is_red(near_child)) {
					color(sibling) = rb_color::red;
					node = parent_node;
					parent_node = parent(node);
					continue;
				}
				color(near_child) = rb_color::black;
				color(sibling) = rb_color::red;
				far_child = sibling;
				rotate_up(near_child);
			}

			color(sibling) = color(parent_node);
			color(parent_node) = rb_color::black;
			color(far_child) = rb_color::black;
			rotate_up(sibling);
			return;
		}
		if (node) {
			color(node) = rb_color::black;
		}
	}

private:
	T* _root = nullptr;
	T* _min  = nullptr;
	T* _max  = nullptr;
	[[no_unique_address]] Compare _compare;
};

} // namespace uexec
