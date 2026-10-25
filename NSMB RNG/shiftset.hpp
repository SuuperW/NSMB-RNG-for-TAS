#pragma once

#include "types.h"

constexpr std::size_t SHIFT_SET_SIZE = 207898;
constexpr uint MAX_SHIFTABLE = 0x1960CF;
static_assert(SHIFT_SET_SIZE > (MAX_SHIFTABLE >> 3));

extern const uint8_t shiftset[SHIFT_SET_SIZE];
