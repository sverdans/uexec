#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <optional>
#include <span>
#include <utility>

#include <boost/asio/buffer.hpp>

#include <common/asio.hpp>
#include <generator/buffer.hpp>
#include <generator/time.hpp>

namespace benchmark {

class send_queue final {
public:
	// Boost.Asio's Linux socket backend accepts up to 64 buffers per write.
	static constexpr size_t capacity = 64;

public:
	bool empty() const noexcept { return _count == 0; }

	bool full() const noexcept { return _count == capacity; }

	void push(temporary_buffer buffer) noexcept {
		assert(buffer && _count < capacity);
		const auto tail = (_head + _count) % capacity;
		_frames[tail].emplace(std::move(buffer));
		++_count;
	}

	std::span<const asio::const_buffer> buffers(timestamp_t timestamp) noexcept {
		assert(!empty());
		const auto count = _count;
		for (size_t i = 0; i < count; ++i) {
			const auto bytes = _frames[(_head + i) % capacity]->bytes();
			if (i != 0 || _offset == 0) {
				std::memcpy(bytes.data(), &timestamp, sizeof(timestamp));
			}
			_buffers[i] = asio::const_buffer{bytes.data(), bytes.size()};
		}
		_buffers.front() += _offset;
		return std::span(_buffers).first(count);
	}

	void consume(size_t bytes) noexcept {
		while (bytes != 0) {
			assert(!empty());
			auto& frame = _frames[_head];
			const auto remaining = frame->bytes().size() - _offset;
			if (bytes < remaining) {
				_offset += bytes;
				return;
			}
			bytes -= remaining;
			frame.reset();
			_head = (_head + 1) % capacity;
			--_count;
			_offset = 0;
		}
	}

private:
	std::array<std::optional<temporary_buffer>, capacity> _frames;
	std::array<asio::const_buffer, capacity> _buffers;
	size_t _head = 0;
	size_t _count = 0;
	size_t _offset = 0;
};

} // namespace benchmark
