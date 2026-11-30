#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <variant>

#include <boost/asio/as_tuple.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/system/system_error.hpp>

#include <common/asio.hpp>
#include <common/static_buffer.hpp>
#include <generator/buffer.hpp>
#include <generator/send_queue.hpp>
#include <generator/time.hpp>
#include <generator/worker_context.hpp>

namespace benchmark {

class client final {
public:
	explicit client(worker_context& context)
		: _context(context)
		, _socket(context.io) {}

public:
	void start() { _context.spawn(connect_and_read()); }

	bool can_send() const noexcept { return _ready && not queue_full(); }

	bool queue_full() const noexcept { return _pending.full(); }

	// The worker flushes once after queuing the rest of the batch.
	bool send(temporary_buffer frame) {
		assert(can_send());
		const bool was_empty = _pending.empty();
		_pending.push(std::move(frame));
		++_outstanding;
		return was_empty;
	}

	void flush() {
		if (not write_pending()) {
			_context.spawn(wait_and_write());
		}
	}

private:
	asio::awaitable<void> connect_and_read() {
		using asio::experimental::awaitable_operators::operator||;

		asio::steady_timer timer(_socket.get_executor(), _context.cfg.startup_deadline);
		const auto outcome = co_await (
			_socket.async_connect(_context.cfg.endpoint, asio::as_tuple(asio::use_awaitable)) ||
			timer.async_wait(asio::use_awaitable)
		);

		if (outcome.index() == 1) {
			throw std::runtime_error("TCP connection timed out during startup-window");
		}

		const auto [error] = std::get<0>(outcome);
		if (error) {
			throw boost::system::system_error(error, "connect");
		}

		_socket.set_option(tcp::no_delay(true));
		_socket.non_blocking(true);
		if (clock_t::now() >= _context.cfg.startup_deadline) {
			throw std::runtime_error("client was not ready before the end of startup-window");
		}

		co_await timer.async_wait(asio::use_awaitable);
		_ready = true;
		co_await read();
	}

	bool write_pending() {
		while (not _pending.empty()) {
			boost::system::error_code error;
			const auto timestamp = to_timestamp(clock_t::now());
			const auto sent = _socket.write_some(_pending.buffers(timestamp), error);
			if (error == asio::error::would_block || error == asio::error::try_again) {
				return false;
			}
			if (error) {
				throw boost::system::system_error(error, "write");
			}
			if (sent == 0) {
				throw std::runtime_error("TCP write made no progress");
			}
			_pending.consume(sent);
		}
		return true;
	}

	asio::awaitable<void> wait_and_write() {
		do {
			co_await _socket.async_wait(tcp::socket::wait_write, asio::use_awaitable);
		} while (not write_pending());
	}

	asio::awaitable<void> read() {
		static_buffer buffer;
		const auto payload = _context.cfg.send_payload;
		size_t offset = 0;
		size_t remaining = payload;
		timestamp_t sent_at = 0;

		while (true) {
			const auto received = co_await _socket.async_read_some(asio::buffer(buffer) + offset, asio::use_awaitable);
			const auto now = clock_t::now();
			const auto received_at = to_timestamp(now);
			const auto buffered = offset + received;

			size_t consumed = 0;
			while (buffered - consumed >= remaining) {
				if (remaining == payload) {
					std::memcpy(&sent_at, buffer.data() + consumed, sizeof(sent_at));
				}
				if (sent_at < 0 || sent_at > received_at) {
					throw std::runtime_error("invalid timestamp in echo response");
				}
				if (_outstanding == 0 || _context.result.latencies.size() == _context.cfg.send_count) {
					throw std::runtime_error("unexpected echo frame");
				}
				--_outstanding;
				_context.result.latencies.push_back(elapsed_latency(sent_at, received_at));
				consumed += remaining;
				remaining = payload;
			}

			if (consumed != 0) {
				_context.result.elapsed = now - _context.cfg.startup_deadline;
			}
			offset = buffered - consumed;
			if (offset == buffer.size()) {
				if (remaining == payload) {
					std::memcpy(&sent_at, buffer.data(), sizeof(sent_at));
				}
				remaining -= offset;
				offset = 0;
			} else if (consumed != 0 && offset != 0) {
				std::memmove(buffer.data(), buffer.data() + consumed, std::min(offset, sizeof(sent_at)));
			}
		}
	}

private:
	worker_context& _context;
	tcp::socket _socket;
	send_queue _pending;
	size_t _outstanding = 0;
	bool _ready = false;
};

} // namespace benchmark
