// Copyright 2026 Andreas Burnickl
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Bit, where the AVR differs from the host: an int of 16 bits, which a mask of
 * a uint16_t must not be shifted in, and a register as the target of SetBits(),
 * ClearBits() and WriteBitGroup(). And bitset, whose constant avr-gcc makes in
 * gnu++11, and whose integer of 64 bits the AVR shifts by its library.
 */

#include <Utl.h>
#include <avr/io.h>
#include <stdint.h>

#include "self_check.h"

namespace self_check {

void CheckBit() {
  uint16_t const volatile top_of_16{0x8000u};
  uint32_t const volatile top_of_32{0x80000000uL};

  uint16_t const value_16{top_of_16};
  bool const read_16{utl::Bit<uint16_t>::ReadBit(value_16, 15)};
  bool const cleared_16{utl::Bit<uint16_t>::ClearBit(value_16, 15) == 0u};
  bool const group_16{utl::Bit<uint16_t>::ReadBitGroup(value_16, 0x0F, 12) ==
                      0x08u};
  Check(read_16 && cleared_16 && group_16,
        F("Bit<uint16_t> reads, clears and shifts down its top bit"));

  uint32_t const value_32{top_of_32};
  Check(utl::Bit<uint32_t>::ToMask(31) == value_32,
        F("Bit<uint32_t> makes the mask of its top bit"));

  GPIOR0 = 0x81;
  utl::Bit<uint8_t>::SetBits(GPIOR0, 0x0C);
  bool const set{GPIOR0 == 0x8D};
  utl::Bit<uint8_t>::ClearBits(GPIOR0, 0x81);
  bool const cleared{GPIOR0 == 0x0C};
  utl::Bit<uint8_t>::WriteBitGroup(GPIOR0, 0xF0, 0xA5);
  bool const written{GPIOR0 == 0xAC};
  Check(set && cleared && written,
        F("SetBits, ClearBits and WriteBitGroup on a register"));

  constexpr utl::bitset<40> kAllButFirst{~utl::bitset<40>{1}};
  static_assert(!kAllButFirst[0] && kAllButFirst[39],
                "a bitset of all bits but one is a constant");
  uint64_t const volatile top_of_64{0x8000000000000000uLL};
  utl::bitset<72> const top{top_of_64};
  Check(top[63] && !top[64] && (top.count() == 1u),
        F("bitset<72> keeps bit 63 of its integer, and no bit past it"));
}

}  // namespace self_check
