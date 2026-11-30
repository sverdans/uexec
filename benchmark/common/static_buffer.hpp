#pragma once

#include <array>
#include <cstdint>

namespace benchmark {

using static_buffer = std::array<std::uint8_t, 64 * 1024>;

} // namespace benchmark
