// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Sine(), whose table lies in flash on the AVR alone, and Xorshift32 and
 * DivideUp(), which compute where an int has 16 bits.
 */

#include <Utl.h>
#include <stdint.h>

#include "self_check.h"

namespace self_check {

void CheckMath() {
  // Read from a volatile, so that nothing here is computed when compiling.
  uint8_t const one{codes[1]};
  auto const eighth{static_cast<uint8_t>(one * 32u)};
  auto const quarter{static_cast<uint8_t>(one * utl::kQuarterTurn)};
  auto const half{static_cast<uint8_t>(one * utl::kHalfTurn)};
  Check((utl::Sine(eighth) == 90) && (utl::Sine(quarter) == 127) &&
            (utl::Cosine(half) == -127),
        F("Sine and Cosine read their table from flash"));

  utl::Xorshift32 random{one};
  uint32_t const first{random()};
  Check((first == 1359758873uL) && (random.Below(10u) == 2u),
        F("Xorshift32 gives the numbers of its seed"));

  auto const large{static_cast<uint16_t>(65534u + one)};
  Check(utl::DivideUp<uint16_t>(large, 2u) == 32768u,
        F("DivideUp rounds up in 16 bits"));
}

}  // namespace self_check
