// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

#include "utl/sine.h"

#include <stdint.h>

#include "utl/array.h"
#include "utl/bit.h"
#include "utl/flash_span.h"
#include "utl/internal/pgmspace.h"

namespace utl {
namespace {

// The angle's bit that marks the second and the fourth quarter, which mirror
// the first and the third, and the bit that marks the lower half, below 0.
constexpr uint8_t kMirroredBit{6u};
constexpr uint8_t kNegativeBit{7u};
// The angle within its quarter.
constexpr uint8_t kWithinQuarter{kQuarterTurn - 1u};

// round(127 * sin(2 * pi * i / 256)) for the first quarter, i = 0 to 64: the
// table ends with the quarter turn itself, which the mirrored quarters read.
constexpr array<uint8_t, kQuarterTurn + 1u> kQuarterSine PROGMEM{
    {0,   3,   6,   9,   12,  16,  19,  22,  25,  28,  31,  34,  37,
     40,  43,  46,  49,  51,  54,  57,  60,  63,  65,  68,  71,  73,
     76,  78,  81,  83,  85,  88,  90,  92,  94,  96,  98,  100, 102,
     104, 106, 107, 109, 111, 112, 113, 115, 116, 117, 118, 120, 121,
     122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127, 127}};

// The index into kQuarterSine of `angle`: its place within its quarter,
// counted from the quarter turn back where the quarter is mirrored.
uint_fast8_t QuarterIndex(uint8_t angle) {
  uint_fast8_t const within{Bit<uint8_t>::ReadBitGroup(angle, kWithinQuarter)};
  bool const mirrored{Bit<uint8_t>::ReadBit(angle, kMirroredBit)};
  return mirrored ? static_cast<uint_fast8_t>(kQuarterTurn - within) : within;
}

}  // namespace

int8_t Sine(uint8_t angle) {
  uint_fast8_t const magnitude{
      flash_span<uint8_t>{kQuarterSine}[QuarterIndex(angle)]};
  auto const positive{static_cast<int8_t>(magnitude)};
  bool const negative{Bit<uint8_t>::ReadBit(angle, kNegativeBit)};
  return negative ? static_cast<int8_t>(-positive) : positive;
}

int8_t Cosine(uint8_t angle) {
  return Sine(static_cast<uint8_t>(angle + kQuarterTurn));
}

}  // namespace utl
