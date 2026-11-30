#pragma once

#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>

namespace benchmark {

namespace asio = boost::asio;
namespace ip = asio::ip;
using tcp = ip::tcp;

} // namespace benchmark
