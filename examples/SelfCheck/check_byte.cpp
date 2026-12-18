// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * `byte`, as avr-gcc 7 builds it in gnu++11, where the tests on the host do not
 * reach: its operators with an int of 16 bits, which a shift by 8 to 15 stays
 * inside, and its aliasing of another object under -Os.
 */

#include <Utl.h>
#include <stdint.h>

#include "self_check.h"

namespace self_check {
namespace {

// The operators are constant in C++11 as well.
static_assert((static_cast<utl::byte>(0x0F) | static_cast<utl::byte>(0xF0)) ==
                  static_cast<utl::byte>(0xFF),
              "byte: | is constant");
static_assert(~static_cast<utl::byte>(0x0F) == static_cast<utl::byte>(0xF0),
              "byte: ~ is constant");

// Out of line, so that the compiler cannot see that both point to one word.
[[gnu::noinline]] uint16_t WriteThroughBoth(uint16_t* word, utl::byte* low) {
  *word = 0x1234u;
  *low = utl::byte{};
  return *word;
}

}  // namespace

void CheckByte() {
  uint8_t const volatile raw{0xA5u};
  auto const value{static_cast<utl::byte>(raw)};

  bool const flipped{~value == static_cast<utl::byte>(0x5A)};
  bool const shifted_up{(value << 4) == static_cast<utl::byte>(0x50)};
  bool const shifted_down{(value >> 4) == static_cast<utl::byte>(0x0A)};
  bool const shifted_out{(value << 12) == utl::byte{}};
  bool const negative{utl::to_integer<int8_t>(value) == -91};
  Check(flipped && shifted_up && shifted_down && shifted_out && negative,
        F("byte flips, shifts and converts its eight bits"));

  auto changed{value};
  changed &= static_cast<utl::byte>(0x0F);
  changed <<= 4;
  changed |= static_cast<utl::byte>(0x0F);
  changed ^= static_cast<utl::byte>(0x01);
  changed >>= 1;
  Check(changed == static_cast<utl::byte>(0x2F),
        F("byte changes in place by each assignment"));

  uint16_t word{0u};
  // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the case
  auto* const low{reinterpret_cast<utl::byte*>(&word)};
  Check(WriteThroughBoth(&word, low) == 0x1200u,
        F("byte aliases the word it is written into"));
}

}  // namespace self_check
