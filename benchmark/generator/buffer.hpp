#pragma once

#include <cassert>
#include <cstddef>
#include <cstring>
#include <limits>
#include <new>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <uexec/mapped_memory.hpp>

namespace benchmark {

class buffer_pool final {
	static size_t storage_size(size_t slots, size_t payload) {
		if (slots == 0 || payload == 0) {
			throw std::invalid_argument("buffer pool requires positive slot count and buffer size");
		}
		if (slots > std::numeric_limits<size_t>::max() / payload) {
			throw std::length_error("send buffer pool size overflow");
		}
		return slots * payload;
	}

public:
	class temporary_buffer final {
	public:
		temporary_buffer(const temporary_buffer&) = delete;

		temporary_buffer& operator=(const temporary_buffer&) = delete;

		temporary_buffer(temporary_buffer&& other) noexcept
			: _pool(std::exchange(other._pool, nullptr))
			, _index(other._index) {}

		temporary_buffer& operator=(temporary_buffer&& other) noexcept {
			if (this != &other) {
				reset();
				_pool = std::exchange(other._pool, nullptr);
				_index = other._index;
			}
			return *this;
		}

		~temporary_buffer() { reset(); }

	public:
		explicit operator bool() const noexcept { return _pool != nullptr; }

		std::span<std::byte> bytes() const noexcept {
			assert(_pool);
			return _pool->bytes(_index);
		}

		void reset() noexcept {
			if (auto* pool = std::exchange(_pool, nullptr)) {
				pool->release(_index);
			}
		}

	private:
		friend class buffer_pool;

		temporary_buffer(buffer_pool& pool, size_t index) noexcept
			: _pool(&pool)
			, _index(index) {}

		buffer_pool* _pool = nullptr;
		size_t _index = 0;
	};

public:
	buffer_pool(size_t slots, size_t payload)
		: _payload(payload)
		, _available(slots)
		, _storage(storage_size(slots, payload))
		, _free(slots) {
		std::memset(_storage.data(), 0, _storage.size());
		std::iota(_free.rbegin(), _free.rend(), size_t{0});
	}

	buffer_pool(const buffer_pool&) = delete;

	buffer_pool& operator=(const buffer_pool&) = delete;

	bool empty() const noexcept { return _available == 0; }

	size_t available() const noexcept { return _available; }

	temporary_buffer alloc() {
		if (empty()) {
			throw std::bad_alloc();
		}
		return temporary_buffer{*this, _free[--_available]};
	}

private:
	std::span<std::byte> bytes(size_t index) noexcept {
		auto* data = static_cast<std::byte*>(_storage.data());
		return {data + index * _payload, _payload};
	}

	void release(size_t index) noexcept {
		_free[_available++] = index;
	}

	size_t _payload;
	size_t _available;
	uexec::mapped_memory _storage;
	std::vector<size_t> _free;
};

using temporary_buffer = buffer_pool::temporary_buffer;

} // namespace benchmark
